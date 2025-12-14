/**
 * @file entity.c
 * @brief Entity-Erstellung - Referenz-Implementierung
 *
 * Diese Datei enthaelt die vollstaendige Implementierung
 * der Entity-Funktionen.
 */

#include <stdlib.h>
#include <string.h>
#include "../shared/entity.h"

/**
 * Erstellt eine neue Entity auf dem Heap.
 *
 * @param x X-Position in Tiles
 * @param y Y-Position in Tiles
 * @param type Entity-Typ (NPC, ENEMY, ITEM)
 * @param sprite Name des Sprites (z.B. "npc1", "slime", "sword")
 * @return Pointer auf die neue Entity, oder NULL bei Fehler
 */
Entity* create_entity(int x, int y, EntityType type, const char *sprite)
{
    /*
     * Schritt 1: Speicher allokieren
     *
     * malloc() reserviert Speicher auf dem HEAP.
     * sizeof(Entity) gibt die Groesse der Entity-Struktur in Bytes.
     */
    Entity *e = (Entity *)malloc(sizeof(Entity));

    /*
     * Schritt 2: Fehlerbehandlung
     *
     * malloc() gibt NULL zurueck wenn kein Speicher verfuegbar.
     */
    if (e == NULL)
    {
        return NULL;
    }

    /*
     * Schritt 3: Felder initialisieren
     */
    e->x = x;
    e->y = y;
    e->type = type;
    e->frame = 0;
    e->move_timer = 0;

    /*
     * Schritt 4: String sicher kopieren
     *
     * strncpy() kopiert maximal n-1 Zeichen und vermeidet Buffer-Overflow.
     * Wir setzen das letzte Zeichen explizit auf '\0'.
     */
    strncpy(e->sprite, sprite, sizeof(e->sprite) - 1);
    e->sprite[sizeof(e->sprite) - 1] = '\0';

    return e;
}

/**
 * Gibt den Speicher einer Entity frei.
 *
 * @param entity Pointer auf die Entity (als void* fuer Kompatibilitaet)
 */
void free_entity(void *entity)
{
    /*
     * free() gibt den mit malloc() reservierten Speicher wieder frei.
     *
     * WICHTIG: Nach free() darf der Pointer nicht mehr verwendet werden!
     * Der Speicher gehoert dem System zurueck.
     */
    free(entity);
}
