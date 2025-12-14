/**
 * @file list.c
 * @brief Generische verkettete Liste - Referenz-Implementierung
 *
 * Diese Datei enthaelt die vollstaendige Implementierung
 * der generischen verketteten Liste.
 */

#include <stdlib.h>
#include "../shared/list.h"

/**
 * Fuegt ein neues Element am Anfang der Liste ein.
 *
 * VISUALISIERUNG:
 *
 * Vorher:  *list -> [A] -> [B] -> NULL
 * Nachher: *list -> [NEU] -> [A] -> [B] -> NULL
 *
 * @param list Pointer auf den Listenhead-Pointer
 * @param data Pointer auf die einzufuegenden Daten
 */
void add_to_list(Node **list, void *data)
{
    /*
     * Schritt 1: Neuen Node erstellen
     */
    Node *new_node = (Node *)malloc(sizeof(Node));

    if (new_node == NULL)
    {
        /* Kein Speicher verfuegbar - nichts tun */
        return;
    }

    /*
     * Schritt 2: Daten setzen
     */
    new_node->data = data;

    /*
     * Schritt 3: Neuen Node an den Anfang setzen
     *
     * Der neue Node zeigt auf den bisherigen ersten Node.
     * *list ist der aktuelle Head (kann NULL sein).
     */
    new_node->next = *list;

    /*
     * Schritt 4: Head aktualisieren
     *
     * Der Head zeigt jetzt auf den neuen Node.
     * Hier sehen wir, warum wir Node** brauchen:
     * Wir aendern den ORIGINAL-Pointer, nicht eine Kopie.
     */
    *list = new_node;
}

/**
 * Loescht ein Element aus der Liste.
 *
 * VISUALISIERUNG:
 *
 * Vorher:  [A] -> [B] -> [C] -> NULL   (B loeschen)
 * Nachher: [A] -> [C] -> NULL
 *
 * @param list Pointer auf den Listenhead-Pointer
 * @param target Pointer auf die zu loeschenden Daten
 */
void delete_from_list(Node **list, void *target)
{
    /*
     * prev zeigt auf den Vorgaenger-Node.
     * curr durchlaeuft die Liste.
     */
    Node *prev = NULL;
    Node *curr = *list;

    /*
     * Liste durchlaufen und Element suchen
     */
    while (curr != NULL)
    {
        if (curr->data == target)
        {
            /*
             * Gefunden! Jetzt den Node aus der Liste entfernen.
             */
            if (prev == NULL)
            {
                /*
                 * Erster Node wird geloescht.
                 * Head muss aktualisiert werden.
                 */
                *list = curr->next;
            }
            else
            {
                /*
                 * Mittlerer oder letzter Node.
                 * Vorgaenger zeigt auf Nachfolger.
                 */
                prev->next = curr->next;
            }

            /*
             * Node freigeben (aber NICHT die Daten!).
             * Die Daten gehoeren dem Aufrufer.
             */
            free(curr);
            return;
        }

        /* Weiter zum naechsten Node */
        prev = curr;
        curr = curr->next;
    }

    /* Nicht gefunden - nichts zu tun */
}

/**
 * Gibt die gesamte Liste frei.
 *
 * WICHTIG: Diese Funktion gibt nur die NODES frei, nicht die Daten!
 *
 * @param list Pointer auf den Listenhead-Pointer
 */
void free_list(Node **list)
{
    Node *curr = *list;

    while (curr != NULL)
    {
        /*
         * WICHTIG: next VORHER speichern!
         *
         * Nach free(curr) duerfen wir nicht mehr auf curr->next zugreifen.
         * Der Speicher gehoert dem System zurueck.
         */
        Node *next = curr->next;

        /* Node freigeben */
        free(curr);

        /* Zum naechsten Node */
        curr = next;
    }

    /* Liste ist jetzt leer */
    *list = NULL;
}
