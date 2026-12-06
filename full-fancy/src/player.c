/**
 * @file player.c
 * @brief Spieler-Initialisierung und -Bewegung
 *
 * Diese Datei implementiert die Spielersteuerung.
 * Die Bewegung ist tile-basiert (keine Pixel-Bewegung).
 *
 * - Jede Bewegung ist genau 1 Tile weit
 * - Kollisionsprüfung erfolgt VOR der Bewegung
 * - Die Blickrichtung ändert sich auch bei blockierter Bewegung
 */

#include "player.h"
#include "map.h"
#include <stddef.h>  /* für NULL */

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
 * - Mit Blickrichtung nach unten (typisch für RPGs)
 * - Ohne Schwert
 * - Lebendig, mit PLAYER_MAX_HP Lebenspunkten
 * - Mit leerem Inventory
 */
void player_init(Player *player, int start_x, int start_y)
{
    player->x = start_x;
    player->y = start_y;
    player->facing = DIR_DOWN;  /* Standardmäßig nach unten schauend */
    player->has_sword = false;  /* Kein Schwert am Anfang */
    player->alive = true;       /* Spieler startet lebendig */
    player->inventory = NULL;   /* Leeres Inventory */
    player->kills = 0;          /* Noch keine Monster besiegt */
    player->attack_timer = 0;   /* Kein Schwerthieb im Gange */
    player->steps = 0;          /* Noch keinen Schritt gemacht */
    player->hp = PLAYER_MAX_HP; /* Volle Lebenspunkte */
    player->hurt_timer = 0;     /* Gerade nicht getroffen */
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
 * 3. Kollision prüfen
 * 4. Falls frei: Position aktualisieren
 *
 * WICHTIG: Die Blickrichtung ändert sich IMMER, auch wenn
 * die Bewegung durch ein Hindernis blockiert wird.
 * Das ist das klassische Retro-RPG-Verhalten.
 */
/* WALK-BEGIN: player-move */
void player_move(Player *player, Map *map, int dx, int dy)
{
    /*
     * Schritt 1: Blickrichtung aktualisieren
     *
     * Die Blickrichtung wird immer gesetzt, auch wenn
     * die Bewegung nicht möglich ist. Das ermöglicht es,
     * sich "umzudrehen" ohne sich zu bewegen.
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
     * Schritt 3: Kollisionsprüfung
     *
     * map_is_solid() prüft:
     * - Ob die Position außerhalb der Map ist
     * - Ob das Tile blockierend ist (Wand, Baum, Wasser)
     */
    if (!map_is_solid(map, new_x, new_y))
    {
        /*
         * Schritt 4: Position aktualisieren
         *
         * Die Position wird nur geändert, wenn das Ziel frei ist.
         */
        player->x = new_x;
        player->y = new_y;
        player->steps++;  /* nur echte Schritte zaehlen, nicht das Laufen gegen eine Wand */
    }

    /*
     * Hinweis: Wenn die Bewegung blockiert ist, passiert nichts
     * (ausser der Blickrichtungs-Aenderung).
     */
}
/* WALK-END: player-move */
