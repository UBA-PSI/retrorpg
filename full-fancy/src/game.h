/**
 * @file game.h
 * @brief Hauptspiel-Definitionen und -Strukturen
 *
 * Diese Datei enthaelt alle gemeinsamen Typen und Funktionen fuer das Spiel.
 * Sie ist das Herzstueck des Frameworks und wird von allen anderen Modulen verwendet.
 *
 * - Dieses Framework trennt Spiellogik von Rendering (das Frontend ist austauschbar)
 * - Die Kamera folgt dem Spieler und zeigt nur einen Ausschnitt der Welt
 * - Entities (NPCs, Gegner, Items) werden in einer verketteten Liste verwaltet
 */

#ifndef GAME_H  /* Neu: Include-Guard: Inhalt zählt nur einmal pro .c-Datei, auch bei mehrfachem #include */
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

/** Anzahl sichtbarer Tiles vertikal (Bildschirmhöhe in Tiles) */
#define SCREEN_TILES_Y 18

/** Pixel pro Tile für raylib-Rendering */
#define TILE_SIZE 48

/*
 * =============================================================================
 * KAMERA
 * =============================================================================
 * Die Kamera bestimmt, welcher Ausschnitt der Welt angezeigt wird.
 * Sie zentriert sich auf den Spieler (mit Clamping an Map-Rändern).
 */

/**
 * @brief Kamera-Struktur für Viewport-Steuerung
 *
 * Die Kamera speichert die Position des oberen linken Ecks des sichtbaren
 * Bereichs in Tile-Koordinaten.
 *
 * HINWEIS: Heißt GameCamera statt Camera um Konflikte mit raylib zu vermeiden.
 */
typedef struct {
    int x;  /**< X-Position des Viewports (linke Kante, in Tiles) */
    int y;  /**< Y-Position des Viewports (obere Kante, in Tiles) */
} GameCamera;

/*
 * =============================================================================
 * INPUT
 * =============================================================================
 * Abstrakte Eingabe-Struktur, die vom Frontend befüllt wird.
 */

/**
 * @brief Eingabe-Struktur für Spielersteuerung
 *
 * Diese Struktur wird vom Frontend befüllt und enthält alle
 * möglichen Spielereingaben. Die Spiellogik arbeitet nur mit dieser
 * Struktur und ist dadurch Frontend-unabhängig.
 */
/* WALK-BEGIN: input-struct */
typedef struct {
    bool up;       /**< Bewegung nach oben (Pfeiltaste/W) */
    bool down;     /**< Bewegung nach unten (Pfeiltaste/S) */
    bool left;     /**< Bewegung nach links (Pfeiltaste/A) */
    bool right;    /**< Bewegung nach rechts (Pfeiltaste/D) */
    bool action;   /**< Aktions-Taste (Leertaste/Enter) */
    bool quit;     /**< Spiel beenden (Q/Escape) */
    bool restart;  /**< Spiel neustarten (R) - für Game Over */
} Input;
/* WALK-END: input-struct */

/*
 * =============================================================================
 * GAME STATE
 * =============================================================================
 * Die zentrale Spielzustand-Struktur, die alle Spieldaten enthält.
 */

/**
 * @brief Hauptspielzustand
 *
 * Diese Struktur enthaelt den gesamten Spielzustand:
 * - Map: Die Spielwelt mit allen Tiles
 * - Player: Der Spieler mit Position und Zustand
 * - Camera: Der aktuelle Viewport
 * - Entities: Liste aller NPCs, Gegner und Items
 * - Particles: Liste aller Partikel (Staub, Funken, Konfetti)
 *
 * Beide Listen benutzen dieselbe generische Liste aus list.h.
 */
/* WALK-BEGIN: game-struct */
typedef struct {
    Map map;           /**< Die geladene Spielwelt */
    Player player;     /**< Der Spieler */
    GameCamera camera; /**< Kamera/Viewport */
    Node *entities;    /**< Liste aller Entities (Daten: Entity*) */
    Node *particles;   /**< Liste aller Partikel (Daten: Particle*) */
    bool running;      /**< Spiel läuft noch? */
    bool victory;      /**< Quest abgeschlossen? (setzt game_update) */
} Game;
/* WALK-END: game-struct */

/*
 * =============================================================================
 * FUNKTIONEN
 * =============================================================================
 */

/**
 * @brief Initialisiert das Spiel
 *
 * Laedt die Map, setzt den Spieler auf die Startposition,
 * initialisiert die Kamera und laedt die Entities.
 *
 * @param game Zeiger auf die Game-Struktur (wird befuellt)
 * @return true bei Erfolg, false bei Fehler (z.B. Map nicht gefunden)
 */
bool game_init(Game *game);

/**
 * @brief Aktualisiert den Spielzustand
 *
 * Verarbeitet Eingaben, bewegt Spieler, aktualisiert Kamera und Entities.
 *
 * @param game Zeiger auf den Spielzustand
 * @param input Die aktuellen Eingaben
 */
void game_update(Game *game, Input input);

/**
 * @brief Raeumt alle Spielressourcen auf
 *
 * Gibt alles zurück, was das Spiel mit malloc geholt hat: Entities, Partikel,
 * Inventar und die Arrays der Karte. Wird am Programmende und vor jedem
 * Neustart aufgerufen. Darf mehrfach aufgerufen werden.
 *
 * @param game Zeiger auf den Spielzustand
 */
void game_cleanup(Game *game);

/**
 * @brief Zentriert die Kamera auf den Spieler
 *
 * Berechnet die Kameraposition so, dass der Spieler möglichst
 * mittig ist. An den Rändern der Map wird geclampt.
 *
 * @param cam Zeiger auf die Kamera
 * @param player Zeiger auf den Spieler
 * @param map Zeiger auf die Map (für Größenberechnung)
 */
void camera_center_on(GameCamera *cam, Player *player, Map *map);

/**
 * @brief Zaehlt die Gegner in einer Entity-Liste
 *
 * @param list Anfang der Liste (Daten: Entity*)
 * @return Anzahl der Entities vom Typ ENTITY_ENEMY
 */
int count_enemies(Node *list);

/*
 * =============================================================================
 * RENDER-INTERFACE
 * =============================================================================
 * Jedes Frontend muss diese Funktionen implementieren. In full-fancy gibt es
 * nur render_raylib.c; ein Terminal-Frontend (render_ascii.c) liegt in simple/shared/.
 */

/* WALK-BEGIN: render-interface */
/**
 * @brief Initialisiert das Rendering-System
 *
 * Wird einmal beim Spielstart aufgerufen.
 * - raylib: Öffnet Fenster, lädt Texturen
 * - Terminal (simple/): schaltet das Terminal um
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
 * @brief Räumt das Rendering-System auf
 *
 * Wird beim Spielende aufgerufen.
 * - raylib: Schließt Fenster, gibt Texturen frei
 * - Terminal (simple/): stellt das Terminal wieder her
 */
void render_cleanup(void);

/**
 * @brief Liest Eingaben vom aktuellen Frontend
 *
 * @return Input-Struktur mit allen gedrückten Tasten
 */
Input get_input(void);
/* WALK-END: render-interface */

#endif /* GAME_H */
