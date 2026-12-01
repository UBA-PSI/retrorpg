/**
 * @file map.h
 * @brief Map-System für die Spielwelt
 *
 * Die Map definiert die Spielwelt als 2D-Grid von Tiles.
 * Jedes Tile hat einen Typ (z.B. Gras, Wand, Baum, Wasser) und kann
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

/** Maximale Höhe der Map in Tiles */
#define MAX_MAP_HEIGHT 256

/** Maximale Anzahl an Render-Layern (für extended format) */
#define MAX_LAYERS 10

/** Maximale Anzahl an Tilesets (für extended format) */
#define MAX_TILESETS 10

/*
 * =============================================================================
 * TILE-TYPEN
 * =============================================================================
 * Jedes Tile in der Map hat einen dieser Typen.
 */

/**
 * @brief Aufzählung aller Tile-Typen
 *
 * Basis-Tiles (für Vorlesung):
 * - TILE_GRASS: Begehbares Gras (Zeichen '.')
 * - TILE_WALL: Blockierende Wand (Zeichen '#')
 * - TILE_TREE: Blockierender Baum (Zeichen 'T')
 * - TILE_WATER: Blockierendes Wasser (Zeichen '~')
 *
 * Erweiterte Tiles (für fancy Map):
 * - TILE_PATH: Begehbarer Weg (Zeichen ',')
 * - TILE_FLOWER: Begehbare Blumen (Zeichen '*')
 * - TILE_BUSH: Blockierender Busch (Zeichen 'B')
 * - TILE_ROCK: Blockierender Fels (Zeichen 'O')
 * - TILE_BRIDGE: Begehbare Brücke (Zeichen '=')
 * - TILE_SAND: Begehbarer Sand (Zeichen ':')
 * - TILE_HOUSE_WALL: Hauswand (Zeichen 'H')
 * - TILE_DOOR: Begehbare Tür (Zeichen 'D')
 * - TILE_FENCE: Blockierender Zaun (Zeichen '|')
 */
/* WALK-BEGIN: tiletype-enum */
/*
 * Neu: Ein enum ist eine Liste von Namen für ganze Zahlen: TILE_GRASS ist 0, TILE_WALL ist 1
 * und so weiter, der Compiler zählt selbst hoch. TILE_COUNT steht zuletzt und ist deshalb die
 * Anzahl der Typen. Ein TileType lässt sich wie ein int vergleichen, im switch und als Array-Index benutzen.
 */
typedef enum {
    TILE_GRASS,      /**< Begehbares Gras '.' */
    TILE_WALL,       /**< Steinmauer '#' (blockiert) */
    TILE_TREE,       /**< Baum 'T' (blockiert) */
    TILE_WATER,      /**< Wasser '~' (blockiert) */
    /* Erweiterte Tiles */
    TILE_PATH,       /**< Begehbarer Erdweg ',' */
    TILE_FLOWER,     /**< Begehbare Blumenwiese '*' */
    TILE_BUSH,       /**< Kleiner Busch 'B' (blockiert) */
    TILE_ROCK,       /**< Felsen 'O' (blockiert) */
    TILE_BRIDGE,     /**< Holzbrücke '=' (begehbar) */
    TILE_SAND,       /**< Sandweg ':' (begehbar) */
    TILE_HOUSE_WALL, /**< Hauswand 'H' (blockiert) */
    TILE_DOOR,       /**< Tür 'D' (begehbar) */
    TILE_FENCE,      /**< Holzzaun '|' (blockiert) */
    TILE_COUNT       /**< Anzahl der Tile-Typen */
} TileType;
/* WALK-END: tiletype-enum */

/*
 * =============================================================================
 * EXTENDED MAP FORMAT STRUKTUREN (für Multi-Layer Rendering)
 * =============================================================================
 */

/**
 * @brief Tileset-Info für extended map format
 *
 * Speichert die Informationen eines Tilesets aus der .emap-Datei.
 * Wird verwendet um Tile-IDs auf Sprite-Positionen zu mappen.
 */
typedef struct {
    char name[64];        /**< Name des Tilesets */
    int firstgid;         /**< Erste globale Tile-ID */
    char image[256];      /**< PNG-Dateiname */
    int columns;          /**< Spalten im Tileset */
} TilesetInfo;

/**
 * @brief Ein Render-Layer im extended format
 *
 * Speichert die Tile-IDs für einen Layer (z.B. ground, grass, water).
 * Tile-ID 0 bedeutet transparent.
 */
typedef struct {
    char name[32];        /**< Layer-Name (z.B. "ground", "water") */
    int *tiles;           /**< Array mit Tile-IDs (dynamisch allokiert) */
} MapLayer;

/*
 * =============================================================================
 * MAP-STRUKTUR
 * =============================================================================
 */

/**
 * @brief Struktur für die Spielwelt
 *
 * Die Map speichert alle Tiles in einem 2D-Array.
 * Die Größe wird beim Laden aus der Datei bestimmt.
 *
 * WICHTIG: Das Array hat eine feste Größe (MAX_MAP_WIDTH x MAX_MAP_HEIGHT), egal
 * wie groß die geladene Karte ist. Es liegt im Game-Struct, und weil main()
 * `Game game;` als lokale Variable anlegt, liegt es auf dem Stack (rund 260 KB).
 * Das ist einfacher als malloc() und reicht hier aus.
 */
/* WALK-BEGIN: map-struct */
typedef struct {
    /* Basis-Format (ASCII Maps) */
    TileType tiles[MAX_MAP_HEIGHT][MAX_MAP_WIDTH];  /**< 2D-Array aller Tiles */
    int width;    /**< Tatsächliche Breite der Map (Spalten) */
    int height;   /**< Tatsächliche Höhe der Map (Zeilen) */
    int start_x;  /**< X-Position des Spielerstarts (aus 'S' geparst) */
    int start_y;  /**< Y-Position des Spielerstarts (aus 'S' geparst) */

    /* Extended Format (Multi-Layer .emap) */
    bool extended;                        /**< true wenn extended format geladen */
    bool *collision;                      /**< Collision-Array (dynamisch, width*height) */
    char tileset_path[256];               /**< Basis-Pfad zu den Tileset-PNGs */
    TilesetInfo tilesets[MAX_TILESETS];   /**< Tileset-Registry */
    int tileset_count;                    /**< Anzahl geladener Tilesets */
    MapLayer layers[MAX_LAYERS];          /**< Render-Layer */
    int layer_count;                      /**< Anzahl geladener Layer */
} Map;
/* WALK-END: map-struct */

/*
 * =============================================================================
 * FUNKTIONEN
 * =============================================================================
 */

/**
 * @brief Lädt eine Map aus einer Textdatei
 *
 * Das Dateiformat ist sehr einfach:
 * - Jede Zeile entspricht einer Zeile in der Map
 * - Jedes Zeichen entspricht einem Tile:
 *   - '.' = Gras (begehbar)
 *   - '#' = Wand (blockiert)
 *   - 'T' = Baum (blockiert)
 *   - '~' = Wasser (blockiert)
 *   - 'S' = Startposition (wird zu Gras)
 *   - weitere Zeichen: siehe char_to_tile() in map.c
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
 * @param map Zeiger auf die Map-Struktur (wird befüllt)
 * @param filename Pfad zur Map-Datei
 * @return true bei Erfolg, false bei Fehler
 */
bool map_load(Map *map, const char *filename);

/**
 * @brief Prüft ob ein Tile blockierend ist
 *
 * Begehbar sind: Gras, Weg, Blumen, Brücke, Sand, Tür. Alle anderen Tiles
 * blockieren (Wand, Baum, Wasser, Busch, Fels, Hauswand, Zaun). Bei
 * .emap-Karten entscheidet stattdessen das Collision-Array der Karte.
 *
 * WICHTIG: Koordinaten außerhalb der Map gelten als blockierend!
 *
 * @param map Zeiger auf die Map
 * @param x X-Koordinate (Spalte)
 * @param y Y-Koordinate (Zeile)
 * @return true wenn das Tile blockiert, false wenn begehbar
 */
bool map_is_solid(Map *map, int x, int y);

/**
 * @brief Gibt den Tile-Typ an einer Position zurück
 *
 * @param map Zeiger auf die Map
 * @param x X-Koordinate (Spalte)
 * @param y Y-Koordinate (Zeile)
 * @return Der TileType an der Position (TILE_WALL für ungültige Koordinaten)
 */
TileType map_get_tile(Map *map, int x, int y);

/**
 * @brief Gibt dynamisch allokierten Speicher der Map frei
 *
 * Muss aufgerufen werden wenn eine extended Map geladen wurde,
 * um die Layer- und Collision-Arrays freizugeben.
 *
 * @param map Zeiger auf die Map
 */
void map_cleanup(Map *map);

#endif /* MAP_H */
