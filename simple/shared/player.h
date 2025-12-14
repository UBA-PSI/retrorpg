/**
 * @file player.h
 * @brief Spieler-Struktur und -Steuerung
 *
 * Der Spieler ist die vom Benutzer gesteuerte Figur im Spiel.
 * Er hat eine Position, eine Blickrichtung und (nach Live-Coding)
 * Inventar-Eigenschaften wie das Schwert.
 *
 * - Die Blickrichtung ist wichtig fuer das Rendering (Sprite-Auswahl)
 * - has_sword und alive werden erst nach dem Live-Coding relevant
 * - player_move() prueft automatisch Kollisionen mit der Map
 */

#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

/* Map wird fuer player_move() benoetigt */
#include "map.h"

/*
 * =============================================================================
 * RICHTUNGEN
 * =============================================================================
 */

/**
 * @brief Blickrichtung des Spielers
 *
 * Die Blickrichtung bestimmt:
 * - Welches Sprite gerendert wird (z.B. player_up.png)
 * - In welche Richtung der Spieler schaut (fuer Interaktionen)
 */
typedef enum {
    DIR_UP = 0,     /**< Spieler schaut nach oben (Norden) */
    DIR_DOWN = 1,   /**< Spieler schaut nach unten (Sueden) */
    DIR_LEFT = 2,   /**< Spieler schaut nach links (Westen) */
    DIR_RIGHT = 3   /**< Spieler schaut nach rechts (Osten) */
} Direction;

/*
 * =============================================================================
 * SPIELER-STRUKTUR
 * =============================================================================
 */

/* Forward-Deklaration fuer Inventory (LinkedList) */
struct Node;

/**
 * @brief Struktur fuer den Spieler
 *
 * Die Spieler-Struktur enthaelt alle Informationen ueber die
 * spielergesteuerte Figur.
 *
 * WICHTIG: has_sword und alive werden erst nach dem Live-Coding
 * Teil der Vorlesung relevant (Entity-Interaktion).
 */
typedef struct {
    int x;              /**< X-Position in Tiles (Spalte) */
    int y;              /**< Y-Position in Tiles (Zeile) */
    Direction facing;   /**< Aktuelle Blickrichtung */
    bool has_sword;     /**< Hat der Spieler ein Schwert? (Post-Live-Coding) */
    bool alive;         /**< Lebt der Spieler noch? (Post-Live-Coding) */
    struct Node *inventory;  /**< Inventory als LinkedList (Item-Namen) */
    int kills;          /**< Anzahl besiegter Monster */
} Player;

/*
 * =============================================================================
 * FUNKTIONEN
 * =============================================================================
 */

/**
 * @brief Initialisiert den Spieler
 *
 * Setzt den Spieler auf die angegebene Position und initialisiert
 * alle anderen Werte auf ihre Standardwerte.
 *
 * @param player Zeiger auf die Player-Struktur
 * @param start_x Start-X-Position (aus Map)
 * @param start_y Start-Y-Position (aus Map)
 */
void player_init(Player *player, int start_x, int start_y);

/**
 * @brief Bewegt den Spieler in eine Richtung
 *
 * Diese Funktion versucht, den Spieler um (dx, dy) zu bewegen.
 * Die Bewegung wird nur ausgefuehrt, wenn das Ziel-Tile begehbar ist.
 *
 * Die Blickrichtung wird IMMER aktualisiert, auch wenn die
 * Bewegung nicht moeglich ist (z.B. gegen eine Wand laufen).
 *
 * @param player Zeiger auf die Player-Struktur
 * @param map Zeiger auf die Map (fuer Kollisionspruefung)
 * @param dx Bewegung in X-Richtung (-1, 0, oder 1)
 * @param dy Bewegung in Y-Richtung (-1, 0, oder 1)
 */
void player_move(Player *player, Map *map, int dx, int dy);

#endif /* PLAYER_H */
