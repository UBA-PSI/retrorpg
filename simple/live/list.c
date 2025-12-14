/**
 * @file list.c
 * @brief Generische verkettete Liste - Stub-Implementierung
 *
 * Diese Datei enthaelt leere Funktionen, die noch implementiert werden muessen.
 *
 * Konzepte:
 * - Node-Struktur mit void* fuer beliebige Daten
 * - Doppelpointer (Node **) um die Liste selbst zu aendern
 * - malloc() fuer dynamische Speicherallokation
 */

#include <stdlib.h>
#include "../shared/list.h"

/**
 * Fuegt ein neues Element am Anfang der Liste ein.
 *
 * TODO:
 * 1. Neuen Node mit malloc() erstellen
 * 2. data-Pointer setzen
 * 3. next auf aktuellen Head setzen
 * 4. Head auf neuen Node setzen
 */
void add_to_list(Node **list, void *data)
{
    /* TODO: Implementieren */
    (void)list;
    (void)data;
}

/**
 * Loescht ein Element aus der Liste.
 *
 * TODO:
 * 1. Liste durchlaufen und Element suchen
 * 2. Vorgaenger auf Nachfolger zeigen lassen
 * 3. Gefundenen Node freigeben
 */
void delete_from_list(Node **list, void *target)
{
    /* TODO: Implementieren */
    (void)list;
    (void)target;
}

/**
 * Gibt die gesamte Liste frei (nur die Nodes, NICHT die Daten!).
 *
 * TODO:
 * 1. Jeden Node durchlaufen
 * 2. Node freigeben
 * 3. WICHTIG: next VORHER merken!
 */
void free_list(Node **list)
{
    /* TODO: Implementieren */
    (void)list;
}
