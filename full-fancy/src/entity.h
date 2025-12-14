/**
 * @file entity.h
 * @brief Entity-Definitionen (NPCs, Gegner, Items)
 *
 * Hier werden die Entity-Strukturen und Funktionen definiert.
 *
 * Konzepte in dieser Datei:
 * - Structs mit verschiedenen Datentypen
 * - Enums fuer Typ-Unterscheidung
 * - Heap-Allokation (Entity* statt Entity)
 */

#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>

/*
 * ============================================================================
 * ENTITY-TYPEN
 * ============================================================================
 *
 * Verschiedene Arten von Entities:
 * - NPC: Dorfbewohner (stehen herum)
 * - ENEMY: Gegner (gefaehrlich ohne Schwert!)
 * - ITEM: Gegenstaende zum Einsammeln
 *
 * Mit einem enum koennen wir diese Typen unterscheiden.
 */

typedef enum {
    ENTITY_NPC,
    ENTITY_ENEMY,
    ENTITY_ITEM
} EntityType;

/*
 * ============================================================================
 * ENTITY-STRUKTUR
 * ============================================================================
 *
 * Jede Entity braucht:
 * - Position (x, y) in Tile-Koordinaten
 * - Typ (NPC, Enemy, Item)
 * - Sprite-Name (fuer Rendering)
 * - Animation-Daten (frame, move_timer)
 */

typedef struct {
    int x, y;
    EntityType type;
    char sprite[32];
    char name[32];              /* Anzeigename für NPCs */
    int frame;
    int move_timer;

    /* Dialog-System für NPCs */
    char dialog[256];           /* Dialog-Text */
    char requires_item[32];     /* Benötigtes Item (leer = keins) */
    char gives_item[32];        /* Item das NPC gibt (leer = keins) */
    char next_npc[32];          /* Hinweis auf nächsten NPC */
    bool has_talked;            /* Schon mit NPC gesprochen? */
} Entity;

/*
 * ============================================================================
 * FUNKTIONEN
 * ============================================================================
 *
 * create_entity() erstellt eine neue Entity auf dem HEAP und gibt einen
 * Pointer zurueck. Heap-Allokation ist noetig, damit die Entity laenger
 * als der aktuelle Funktionsaufruf existiert.
 *
 * free_entity() nimmt void* statt Entity*, damit sie mit der generischen
 * Liste kompatibel ist.
 */

Entity* create_entity(int x, int y, EntityType type, const char *sprite);
void free_entity(void *entity);

#endif /* ENTITY_H */
