/**
 * @file list.c
 * @brief Generische verkettete Liste - Implementation
 *
 * Konzepte:
 * - malloc() fuer Node-Erstellung
 * - Pointer-Manipulation
 * - Traversierung der Liste
 * - Spezialfall: Loeschen des ersten Elements
 */

#include <stdlib.h>
#include "list.h"

/**
 * Fügt ein neues Element am ANFANG der Liste ein.
 *
 * Das Einfügen am Anfang ist O(1) - konstante Zeit!
 * Wir müssen nicht durch die ganze Liste laufen.
 *
 * ALGORITHMUS:
 * 1. Neuen Node erstellen
 * 2. Daten-Pointer setzen
 * 3. next auf aktuellen Head setzen
 * 4. Head auf neuen Node setzen
 *
 * VISUALISIERUNG:
 *
 *   Vorher:       *list -> [A] -> [B] -> NULL
 *
 *   Schritt 1-2:  new_node{data}
 *
 *   Schritt 3:    new_node -> [A] -> [B] -> NULL
 *                 *list -----^
 *
 *   Schritt 4:    *list -> new_node -> [A] -> [B] -> NULL
 */
/* WALK-BEGIN: add-to-list */
void add_to_list(Node **list, void *data)
{
    /* Neuen Node auf dem Heap erstellen */
    Node *new_node = malloc(sizeof(Node));

    /* Allokation fehlgeschlagen? Einfach abbrechen */
    if (new_node == NULL)
    {
        return;
    }

    /* Daten-Pointer setzen */
    new_node->data = data;

    /*
     * next auf aktuellen Head setzen
     * (auch wenn *list NULL ist - dann zeigt next auf NULL)
     */
    new_node->next = *list;

    /*
     * Head auf neuen Node setzen
     *
     * WICHTIG: Wir ändern *list, nicht list!
     * list ist die Adresse des Pointers
     * *list ist der Pointer selbst
     */
    *list = new_node;
}
/* WALK-END: add-to-list */

/**
 * Löscht ein Element aus der Liste (basierend auf Daten-Pointer).
 *
 * Wir suchen nach dem Node, dessen data == target ist.
 * Dann wird dieser Node aus der Liste entfernt und freigegeben.
 *
 * WICHTIG: Die DATEN werden NICHT freigegeben - nur der Node!
 * Die Daten müssen separat freigegeben werden.
 *
 * SPEZIALFALL: Löschen des ersten Elements
 * Wenn der zu löschende Node der Head ist, müssen wir *list ändern.
 *
 * ALGORITHMUS:
 * 1. prev = NULL, curr = *list
 * 2. Solange curr != NULL:
 *    a) Wenn curr->data == target:
 *       - Wenn prev == NULL: *list = curr->next (war Head)
 *       - Sonst: prev->next = curr->next (war nicht Head)
 *       - free(curr)
 *       - return
 *    b) prev = curr, curr = curr->next
 */
/* WALK-BEGIN: delete-from-list */
void delete_from_list(Node **list, void *target)
{
    /* prev zeigt auf den vorherigen Node (NULL am Anfang) */
    Node *prev = NULL;

    /* curr ist der aktuelle Node (beginnt beim Head) */
    Node *curr = *list;

    /* Liste durchlaufen */
    while (curr != NULL)
    {
        /* Gesuchtes Element gefunden? */
        if (curr->data == target)
        {
            /*
             * Element aus der Kette entfernen
             */
            if (prev == NULL)
            {
                /*
                 * curr ist der Head (erstes Element)
                 * Head muss auf das nächste Element zeigen
                 */
                *list = curr->next;
            }
            else
            {
                /*
                 * curr ist nicht der Head
                 * prev muss auf curr's Nachfolger zeigen
                 *
                 * Vorher:  [prev] -> [curr] -> [next]
                 * Nachher: [prev] ---------> [next]
                 */
                prev->next = curr->next;
            }

            /* Node freigeben (NICHT die Daten!) */
            free(curr);

            /* Fertig - nur ein Element löschen */
            return;
        }

        /* Zum nächsten Element */
        prev = curr;
        curr = curr->next;
    }

    /* Element nicht gefunden - nichts zu tun */
}
/* WALK-END: delete-from-list */

/**
 * Gibt die gesamte Liste frei (nur die Nodes, NICHT die Daten!).
 *
 * WICHTIG: Die Daten müssen vorher separat freigegeben werden!
 *
 * WARUM BRAUCHEN WIR next ZWISCHENSPEICHERN?
 * ------------------------------------------
 * Nach free(curr) ist curr->next ungültig!
 * Wir müssen uns next VORHER merken.
 *
 * FALSCH:
 *   while (curr != NULL) {
 *       free(curr);
 *       curr = curr->next;  // CRASH! curr wurde gerade freigegeben
 *   }
 *
 * RICHTIG:
 *   while (curr != NULL) {
 *       Node *next = curr->next;  // ERST merken
 *       free(curr);               // DANN freigeben
 *       curr = next;              // Weiter mit gemerkem next
 *   }
 */
/* WALK-BEGIN: free-list */
void free_list(Node **list)
{
    Node *curr = *list;

    while (curr != NULL)
    {
        /* Nächsten Node JETZT merken (bevor wir curr freigeben) */
        Node *next = curr->next;

        /* Node freigeben (NICHT die Daten - die wurden vorher freigegeben) */
        free(curr);

        /* Zum nächsten Node */
        curr = next;
    }

    /* Liste ist jetzt leer */
    *list = NULL;
}
/* WALK-END: free-list */
