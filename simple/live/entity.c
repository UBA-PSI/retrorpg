/**
 * @file entity.c
 * @brief Entity-Erstellung - Stub-Implementierung
 *
 * Diese Datei enthaelt leere Funktionen, die noch implementiert werden muessen.
 *
 * Konzepte:
 * - Heap-Allokation mit malloc()
 * - Warum Entity* statt Entity zurueckgeben
 * - strncpy() fuer sichere String-Kopie
 */

#include <stdlib.h>
#include <string.h>
#include "../shared/entity.h"

/**
 * Erstellt eine neue Entity auf dem Heap.
 *
 * TODO:
 * 1. Speicher mit malloc(sizeof(Entity)) allokieren
 * 2. Alle Felder initialisieren (x, y, type, sprite, frame, move_timer)
 * 3. String sicher kopieren mit strncpy()
 * 4. Pointer zurueckgeben
 */
Entity* create_entity(int x, int y, EntityType type, const char *sprite)
{
    /* TODO: Implementieren */
    (void)x;
    (void)y;
    (void)type;
    (void)sprite;
    return NULL;
}

/**
 * Gibt den Speicher einer Entity frei.
 *
 * Nimmt void* statt Entity* fuer Kompatibilitaet mit der generischen Liste.
 *
 * TODO: Einfach free() aufrufen
 */
void free_entity(void *entity)
{
    /* TODO: Implementieren */
    (void)entity;
}
