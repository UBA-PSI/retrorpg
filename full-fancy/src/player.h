/**
 * @file player.h
 * @brief Spieler-Struktur und -Steuerung
 *
 * Der Spieler ist die vom Benutzer gesteuerte Figur im Spiel.
 * Er hat eine Position, eine Blickrichtung und Inventar-Eigenschaften.
 *
 * - Die Blickrichtung ist wichtig fuer das Rendering (Sprite-Auswahl)
 * - has_sword und alive werden fuer Entity-Interaktionen verwendet
 * - hp (Lebenspunkte) und hurt_timer (kurze Unverwundbarkeit) gehoeren zum Kampf
 * - player_move() prueft automatisch Kollisionen mit der Map
 */

#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>

/* Map wird für player_move() benötigt */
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
 * - Welche Zeile des Sprite-Sheets gezeichnet wird (get_char_sprite_rect)
 * - In welche Richtung der Spieler schaut (für Interaktionen)
 *
 * Die Werte sind so gewählt, dass sie als Array-Index verwendet werden können
 * (enum: siehe map.h; hier legen wir die Zahlen mit = 0, = 1 ... selbst fest).
 */
typedef enum {
    DIR_UP = 0,     /**< Spieler schaut nach oben (Norden) */
    DIR_DOWN = 1,   /**< Spieler schaut nach unten (Süden) */
    DIR_LEFT = 2,   /**< Spieler schaut nach links (Westen) */
    DIR_RIGHT = 3   /**< Spieler schaut nach rechts (Osten) */
} Direction;

/*
 * =============================================================================
 * SPIELER-STRUKTUR
 * =============================================================================
 */

/* Forward-Deklaration für Inventory (LinkedList) */
struct Node;

/** Lebenspunkte beim Start (und nach einem Neustart) */
#define PLAYER_MAX_HP 3

/**
 * @brief Struktur fuer den Spieler
 *
 * Die Spieler-Struktur enthaelt alle Informationen ueber die
 * spielergesteuerte Figur.
 */
/* WALK-BEGIN: player-struct */
typedef struct {
    int x;              /**< X-Position in Tiles (Spalte) */
    int y;              /**< Y-Position in Tiles (Zeile) */
    Direction facing;   /**< Aktuelle Blickrichtung */
    bool has_sword;     /**< Hat der Spieler ein Schwert? */
    bool alive;         /**< Lebt der Spieler noch? */
    struct Node *inventory;  /**< Inventory als LinkedList (Item-Namen) */
    int kills;          /**< Anzahl besiegter Monster */
    int attack_timer;   /**< > 0 während eines Schwerthiebs (zählt Frames runter) */
    int steps;          /**< Anzahl der Schritte, die der Spieler wirklich gegangen ist */
    int hp;             /**< Lebenspunkte; bei 0 ist alive == false (Game Over) */
    int hurt_timer;     /**< > 0 nach einem Treffer: kurz unverwundbar, Spieler blinkt (zählt Frames runter) */
} Player;
/* WALK-END: player-struct */

/*
 * =============================================================================
 * FUNKTIONEN
 * =============================================================================
 */

/**
 * @brief Initialisiert den Spieler
 *
 * Setzt den Spieler auf die angegebene Position und initialisiert
 * alle anderen Werte auf ihre Standardwerte:
 * - Blickrichtung: DIR_DOWN (nach unten schauend)
 * - has_sword: false (kein Schwert)
 * - alive: true (lebendig)
 * - hp: PLAYER_MAX_HP (volle Lebenspunkte)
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
 * Die Bewegung wird nur ausgeführt, wenn das Ziel-Tile begehbar ist.
 *
 * Die Blickrichtung wird IMMER aktualisiert, auch wenn die
 * Bewegung nicht möglich ist (z.B. gegen eine Wand laufen).
 *
 * @param player Zeiger auf die Player-Struktur
 * @param map Zeiger auf die Map (für Kollisionsprüfung)
 * @param dx Bewegung in X-Richtung (-1, 0, oder 1)
 * @param dy Bewegung in Y-Richtung (-1, 0, oder 1)
 *
 * Beispiele:
 * - Nach oben: player_move(player, map, 0, -1)
 * - Nach unten: player_move(player, map, 0, 1)
 * - Nach links: player_move(player, map, -1, 0)
 * - Nach rechts: player_move(player, map, 1, 0)
 */
void player_move(Player *player, Map *map, int dx, int dy);

#endif /* PLAYER_H */
