/**
 * @file player.c
 * @brief Spieler-Initialisierung und -Bewegung
 *
 * Diese Datei implementiert die Spielersteuerung.
 * Die Bewegung ist tile-basiert (keine Pixel-Bewegung).
 *
 * - Jede Bewegung ist genau 1 Tile weit
 * - Kollisionspruefung erfolgt VOR der Bewegung
 * - Die Blickrichtung aendert sich auch bei blockierter Bewegung
 */

#include "player.h"
#include "map.h"
#include <stddef.h>  /* fuer NULL */

/*
 * =============================================================================
 * INITIALISIERUNG
 * =============================================================================
 */

/**
 * Initialisiert den Spieler auf der Startposition.
 *
 * Der Spieler startet:
 * - An der Position (start_x, start_y)
 * - Mit Blickrichtung nach unten (typisch fuer RPGs)
 * - Ohne Schwert
 * - Lebendig
 * - Mit leerem Inventory
 */
void player_init(Player *player, int start_x, int start_y)
{
    player->x = start_x;
    player->y = start_y;
    player->facing = DIR_DOWN;  /* Standardmaessig nach unten schauend */
    player->has_sword = false;  /* Kein Schwert am Anfang */
    player->alive = true;       /* Spieler startet lebendig */
    player->inventory = NULL;   /* Leeres Inventory */
    player->kills = 0;          /* Noch keine Monster besiegt */
}

/*
 * =============================================================================
 * BEWEGUNG
 * =============================================================================
 */

/**
 * Bewegt den Spieler in eine Richtung.
 *
 * Der Algorithmus:
 * 1. Blickrichtung basierend auf dx/dy aktualisieren
 * 2. Zielposition berechnen
 * 3. Kollision pruefen
 * 4. Falls frei: Position aktualisieren
 */
void player_move(Player *player, Map *map, int dx, int dy)
{
    /*
     * Schritt 1: Blickrichtung aktualisieren
     */
    if (dy < 0)
    {
        player->facing = DIR_UP;
    }
    else if (dy > 0)
    {
        player->facing = DIR_DOWN;
    }
    else if (dx < 0)
    {
        player->facing = DIR_LEFT;
    }
    else if (dx > 0)
    {
        player->facing = DIR_RIGHT;
    }

    /*
     * Schritt 2: Zielposition berechnen
     */
    int new_x = player->x + dx;
    int new_y = player->y + dy;

    /*
     * Schritt 3: Kollisionspruefung
     */
    if (!map_is_solid(map, new_x, new_y))
    {
        /*
         * Schritt 4: Position aktualisieren
         */
        player->x = new_x;
        player->y = new_y;
    }
}
