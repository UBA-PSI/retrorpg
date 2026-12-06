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
 * - Funktionspointer (Gegnerverhalten, siehe Behavior)
 */

#ifndef ENTITY_H
#define ENTITY_H

#include <stdbool.h>
#include "map.h"   /* fuer Map* im Behavior-Typ */

/*
 * ============================================================================
 * ENTITY-TYPEN
 * ============================================================================
 *
 * Verschiedene Arten von Entities:
 * - NPC: Dorfbewohner (stehen herum)
 * - ENEMY: Gegner (Kontakt kostet ein Leben, nur das Schwert besiegt ihn)
 * - ITEM: Gegenstaende zum Einsammeln
 *
 * Mit einem enum (Liste benannter Ganzzahlen, siehe map.h) koennen wir diese Typen unterscheiden.
 */

typedef enum {
    ENTITY_NPC,
    ENTITY_ENEMY,
    ENTITY_ITEM
} EntityType;

/*
 * ============================================================================
 * GEGNERVERHALTEN ALS FUNKTIONSPOINTER
 * ============================================================================
 *
 * Verschiedene Gegner sollen sich verschieden verhalten:
 *   - "wander": laeuft zufaellig herum
 *   - "chase":  verfolgt den Spieler, wenn er nah genug ist
 *   - "patrol": laeuft geradeaus hin und her
 *
 * Statt in update_enemies() ein grosses if/else ueber alle Typen zu bauen,
 * speichert jede Entity einen POINTER AUF IHRE VERHALTENS-FUNKTION.
 * update_enemies() ruft dann einfach  e->behavior(e, map, px, py)  auf,
 * egal welche Funktion dahinter steckt.
 *
 * Der Typ "Behavior" ist ein Funktionspointer-Typ. Gelesen von innen nach aussen:
 *
 *   typedef void (*Behavior)(Entity *self, Map *map, int player_x, int player_y);
 *                 ^^^^^^^^^^
 *                 Behavior ist ein Pointer auf eine Funktion,
 *                 die (Entity*, Map*, int, int) bekommt und void zurueckgibt.
 *
 * Jede Funktion mit genau dieser Signatur passt hinein, z.B.
 *   void behavior_wander(Entity *self, Map *map, int player_x, int player_y);
 *
 * Damit wir "Entity" im Behavior-Typ benutzen koennen, BEVOR das Struct
 * vollstaendig definiert ist, sagen wir dem Compiler vorab:
 * "Es gibt ein struct Entity, Details folgen gleich."
 */

/* WALK-BEGIN: behavior-typedef */
typedef struct Entity Entity;

typedef void (*Behavior)(Entity *self, Map *map, int player_x, int player_y);
/* WALK-END: behavior-typedef */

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
 * - Bei Gegnern: ein Verhalten (Funktionspointer, siehe oben)
 */

/* WALK-BEGIN: entity-struct */
struct Entity {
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

    /* Gegner-KI (nur fuer ENTITY_ENEMY, sonst NULL) */
    Behavior behavior;          /* Pointer auf die Verhaltens-Funktion */
    int patrol_dx;              /* Laufrichtung beim Patrouillieren: +1 oder -1 */

    /* Kampf (nur für Gegner) */
    int hp;                     /* Lebenspunkte: bei 0 ist der Gegner besiegt */
    int hit_timer;              /* > 0 nach einem Treffer: blinkt und ist benommen */

    /* Nur fürs Zeichnen (weiche Bewegung, siehe render_raylib.c).
     * Die Spiellogik benutzt ausschließlich x und y. */
    float draw_x, draw_y;
};
/* WALK-END: entity-struct */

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
 *
 * Neu: const char *sprite heißt, die Funktion darf den Text nur lesen, nicht verändern.
 */

Entity* create_entity(int x, int y, EntityType type, const char *sprite);
void free_entity(void *entity);

#endif /* ENTITY_H */
