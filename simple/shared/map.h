/**
 * @file map.h
 * @brief Map-System fuer die Spielwelt
 *
 * Die Map definiert die Spielwelt als 2D-Grid von Tiles.
 * Jedes Tile hat einen Typ (Gras, Wand, Baum, Wasser) und kann
 * begehbar (solid=false) oder blockierend (solid=true) sein.
 *
 * - Maps werden aus einfachen Textdateien geladen
 * - Jedes Zeichen in der Datei entspricht einem Tile
 * - Das 'S'-Zeichen markiert die Spieler-Startposition
 */

#ifndef MAP_H
#define MAP_H

#include <stdbool.h>

/*
 * =============================================================================
 * KONSTANTEN
 * =============================================================================
 */

/** Maximale Breite der Map in Tiles */
#define MAX_MAP_WIDTH 256

/** Maximale Hoehe der Map in Tiles */
#define MAX_MAP_HEIGHT 256

/*
 * =============================================================================
 * TILE-TYPEN
 * =============================================================================
 * Jedes Tile in der Map hat einen dieser Typen.
 */

/**
 * @brief Aufzaehlung aller Tile-Typen
 *
 * Basis-Tiles:
 * - TILE_GRASS: Begehbares Gras (Zeichen '.')
 * - TILE_WALL: Blockierende Wand (Zeichen '#')
 * - TILE_TREE: Blockierender Baum (Zeichen 'T')
 * - TILE_WATER: Blockierendes Wasser (Zeichen '~')
 */
typedef enum {
    TILE_GRASS,      /**< Begehbares Gras '.' */
    TILE_WALL,       /**< Steinmauer '#' (blockiert) */
    TILE_TREE,       /**< Baum 'T' (blockiert) */
    TILE_WATER,      /**< Wasser '~' (blockiert) */
    TILE_COUNT       /**< Anzahl der Tile-Typen */
} TileType;

/*
 * =============================================================================
 * MAP-STRUKTUR
 * =============================================================================
 */

/**
 * @brief Struktur fuer die Spielwelt
 *
 * Die Map speichert alle Tiles in einem 2D-Array.
 * Die Groesse wird beim Laden aus der Datei bestimmt.
 *
 * WICHTIG: Das Array ist statisch allokiert (MAX_MAP_WIDTH x MAX_MAP_HEIGHT).
 * Das ist einfacher als dynamische Allokation und ausreichend fuer unsere Zwecke.
 */
typedef struct {
    TileType tiles[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];  /**< 2D-Array aller Tiles */
    int width;    /**< Tatsaechliche Breite der Map (Spalten) */
    int height;   /**< Tatsaechliche Hoehe der Map (Zeilen) */
    int start_x;  /**< X-Position des Spielerstarts (aus 'S' geparst) */
    int start_y;  /**< Y-Position des Spielerstarts (aus 'S' geparst) */
} Map;

/*
 * =============================================================================
 * FUNKTIONEN
 * =============================================================================
 */

/**
 * @brief Laedt eine Map aus einer Textdatei
 *
 * Das Dateiformat ist sehr einfach:
 * - Jede Zeile entspricht einer Zeile in der Map
 * - Jedes Zeichen entspricht einem Tile:
 *   - '.' = Gras (begehbar)
 *   - '#' = Wand (blockiert)
 *   - 'T' = Baum (blockiert)
 *   - '~' = Wasser (blockiert)
 *   - 'S' = Startposition (wird zu Gras)
 *
 * Beispiel einer kleinen Map:
 * @code
 * #####
 * #...#
 * #.S.#
 * #...#
 * #####
 * @endcode
 *
 * @param map Zeiger auf die Map-Struktur (wird befuellt)
 * @param filename Pfad zur Map-Datei
 * @return true bei Erfolg, false bei Fehler
 */
bool map_load(Map *map, const char *filename);

/**
 * @brief Prueft ob ein Tile blockierend ist
 *
 * Blockierende Tiles sind: Wand, Baum, Wasser
 * Nicht-blockierende Tiles sind: Gras
 *
 * WICHTIG: Koordinaten ausserhalb der Map gelten als blockierend!
 *
 * @param map Zeiger auf die Map
 * @param x X-Koordinate (Spalte)
 * @param y Y-Koordinate (Zeile)
 * @return true wenn das Tile blockiert, false wenn begehbar
 */
bool map_is_solid(Map *map, int x, int y);

/**
 * @brief Gibt den Tile-Typ an einer Position zurueck
 *
 * @param map Zeiger auf die Map
 * @param x X-Koordinate (Spalte)
 * @param y Y-Koordinate (Zeile)
 * @return Der TileType an der Position (TILE_WALL fuer ungueltige Koordinaten)
 */
TileType map_get_tile(Map *map, int x, int y);

#endif /* MAP_H */
