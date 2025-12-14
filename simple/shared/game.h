/**
 * @file game.h
 * @brief Hauptspiel-Definitionen und -Strukturen
 *
 * Diese Datei enthaelt alle gemeinsamen Typen und Funktionen fuer das Spiel.
 * Sie ist das Herzstueck des Frameworks und wird von allen anderen Modulen verwendet.
 *
 * - Dieses Framework trennt Spiellogik von Rendering (zwei separate Frontends)
 * - Die Kamera folgt dem Spieler und zeigt nur einen Ausschnitt der Welt
 * - Entities (NPCs, Gegner, Items) werden im Live-Coding hinzugefuegt
 */

#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include "map.h"
#include "player.h"
#include "list.h"

/*
 * =============================================================================
 * KONSTANTEN
 * =============================================================================
 */

/** Anzahl sichtbarer Tiles horizontal (Bildschirmbreite in Tiles) */
#define SCREEN_TILES_X 25

/** Anzahl sichtbarer Tiles vertikal (Bildschirmhoehe in Tiles) */
#define SCREEN_TILES_Y 18

/** Pixel pro Tile fuer raylib-Rendering */
#define TILE_SIZE 48

/*
 * =============================================================================
 * KAMERA
 * =============================================================================
 * Die Kamera bestimmt, welcher Ausschnitt der Welt angezeigt wird.
 * Sie zentriert sich auf den Spieler (mit Clamping an Map-Raendern).
 */

/**
 * @brief Kamera-Struktur fuer Viewport-Steuerung
 *
 * Die Kamera speichert die Position des oberen linken Ecks des sichtbaren
 * Bereichs in Tile-Koordinaten.
 *
 * HINWEIS: Heisst GameCamera statt Camera um Konflikte mit raylib zu vermeiden.
 */
typedef struct {
    int x;  /**< X-Position des Viewports (linke Kante, in Tiles) */
    int y;  /**< Y-Position des Viewports (obere Kante, in Tiles) */
} GameCamera;

/*
 * =============================================================================
 * INPUT
 * =============================================================================
 * Abstrakte Eingabe-Struktur, die von beiden Frontends befuellt wird.
 */

/**
 * @brief Eingabe-Struktur fuer Spielersteuerung
 *
 * Diese Struktur wird von den Frontends befuellt und enthaelt alle
 * moeglichen Spielereingaben. Die Spiellogik arbeitet nur mit dieser
 * Struktur und ist dadurch Frontend-unabhaengig.
 */
typedef struct {
    bool up;       /**< Bewegung nach oben (Pfeiltaste/W) */
    bool down;     /**< Bewegung nach unten (Pfeiltaste/S) */
    bool left;     /**< Bewegung nach links (Pfeiltaste/A) */
    bool right;    /**< Bewegung nach rechts (Pfeiltaste/D) */
    bool action;   /**< Aktions-Taste (Leertaste/Enter) */
    bool quit;     /**< Spiel beenden (Q/Escape) */
    bool restart;  /**< Spiel neustarten (R) - fuer Game Over */
} Input;

/*
 * =============================================================================
 * GAME STATE
 * =============================================================================
 * Die zentrale Spielzustand-Struktur, die alle Spieldaten enthaelt.
 */

/**
 * @brief Hauptspielzustand
 *
 * Diese Struktur enthaelt den gesamten Spielzustand:
 * - Map: Die Spielwelt mit allen Tiles
 * - Player: Der Spieler mit Position und Zustand
 * - Camera: Der aktuelle Viewport
 * - Entities: Liste aller NPCs, Gegner und Items (anfangs NULL)
 *
 * WICHTIG: game.entities ist zu Beginn NULL und wird erst nach dem
 * Live-Coding-Teil der Vorlesung befuellt!
 */
typedef struct {
    Map map;           /**< Die geladene Spielwelt */
    Player player;     /**< Der Spieler */
    GameCamera camera; /**< Kamera/Viewport */
    Node *entities;    /**< Liste aller Entities (NULL bis Live-Coding) */
    bool running;      /**< Spiel laeuft noch? */
} Game;

/*
 * =============================================================================
 * FUNKTIONEN
 * =============================================================================
 */

/**
 * @brief Initialisiert das Spiel
 *
 * Laedt die Map, setzt den Spieler auf die Startposition und
 * initialisiert die Kamera. Entities bleiben NULL.
 *
 * @param game Zeiger auf die Game-Struktur (wird befuellt)
 * @return true bei Erfolg, false bei Fehler (z.B. Map nicht gefunden)
 */
bool game_init(Game *game);

/**
 * @brief Aktualisiert den Spielzustand
 *
 * Verarbeitet Eingaben, bewegt Spieler, aktualisiert Kamera und
 * (nach Live-Coding) auch Entities.
 *
 * @param game Zeiger auf den Spielzustand
 * @param input Die aktuellen Eingaben
 */
void game_update(Game *game, Input input);

/**
 * @brief Raeumt alle Spielressourcen auf
 *
 * Gibt allen dynamisch allokierten Speicher frei (vor allem die
 * Entity-Liste nach dem Live-Coding).
 *
 * @param game Zeiger auf den Spielzustand
 */
void game_cleanup(Game *game);

/**
 * @brief Zentriert die Kamera auf den Spieler
 *
 * Berechnet die Kameraposition so, dass der Spieler moeglichst
 * mittig ist. An den Raendern der Map wird geclampt.
 *
 * @param cam Zeiger auf die Kamera
 * @param player Zeiger auf den Spieler
 * @param map Zeiger auf die Map (fuer Groessenberechnung)
 */
void camera_center_on(GameCamera *cam, Player *player, Map *map);

/*
 * =============================================================================
 * RENDER-INTERFACE
 * =============================================================================
 * Diese Funktionen muessen von den Frontends implementiert werden.
 * Sie sind in render_raylib.c bzw. render_ascii.c definiert.
 */

/**
 * @brief Initialisiert das Rendering-System
 *
 * Wird einmal beim Spielstart aufgerufen.
 * - raylib: Oeffnet Fenster, laedt Texturen
 * - ASCII: Konfiguriert Terminal (Raw-Mode, etc.)
 */
void render_init(void);

/**
 * @brief Rendert einen Frame
 *
 * Zeichnet Map, Spieler und Entities.
 *
 * @param game Zeiger auf den Spielzustand
 */
void render_frame(Game *game);

/**
 * @brief Raeumt das Rendering-System auf
 *
 * Wird beim Spielende aufgerufen.
 * - raylib: Schliesst Fenster, gibt Texturen frei
 * - ASCII: Stellt Terminal-Modus wieder her
 */
void render_cleanup(void);

/**
 * @brief Liest Eingaben vom aktuellen Frontend
 *
 * @return Input-Struktur mit allen gedrueckten Tasten
 */
Input get_input(void);

#endif /* GAME_H */
