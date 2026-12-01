/**
 * @file map.c
 * @brief Map-Laden und -Zugriff
 *
 * Diese Datei implementiert das Laden von Maps aus Textdateien
 * und Hilfsfunktionen für den Zugriff auf Tile-Daten.
 *
 * - map_load() zeigt grundlegende Datei-Operationen in C
 * - Die Fehlerbehandlung ist bewusst einfach gehalten
 * - In einem "echten" Spiel würde man mehr Validierung machen
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "map.h"

/*
 * =============================================================================
 * HILFSFUNKTIONEN
 * =============================================================================
 */

/**
 * Konvertiert ein Zeichen aus der Map-Datei in einen TileType.
 *
 * Diese Funktion ist "static", d.h. nur in dieser Datei sichtbar.
 * Das ist gute Praxis für Hilfsfunktionen, die nicht exportiert werden sollen.
 *
 * @param c Das Zeichen aus der Map-Datei
 * @return Der entsprechende TileType
 */
static TileType char_to_tile(char c)
{
    /* WALK-BEGIN: char-to-tile */
    switch (c)
    {
        case '.':
        case 'S':  /* Startposition wird zu Gras */
            return TILE_GRASS;

        case '#':
            return TILE_WALL;

        case 'T':
            return TILE_TREE;

        case '~':
            return TILE_WATER;

        /* Erweiterte Tiles */
        case ',':
            return TILE_PATH;

        case '*':
            return TILE_FLOWER;

        case 'B':
            return TILE_BUSH;

        case 'O':
            return TILE_ROCK;

        case '=':
            return TILE_BRIDGE;

        case ':':
            return TILE_SAND;

        case 'H':
            return TILE_HOUSE_WALL;

        case 'D':
            return TILE_DOOR;

        case '|':
            return TILE_FENCE;

        default:
            /* Unbekannte Zeichen werden zu Wand (sicher) */
            return TILE_WALL;
    }
    /* WALK-END: char-to-tile */
}

/*
 * =============================================================================
 * FORMAT-ERKENNUNG
 * =============================================================================
 */

/**
 * Prüft ob eine Datei das extended Map-Format (.emap) hat.
 * Erkennt Format anhand des Headers "# Extended Map Format".
 */
static bool is_extended_format(const char *filename)
{
    /* Prüfe Dateiendung */
    const char *ext = strrchr(filename, '.');
    if (ext != NULL && strcmp(ext, ".emap") == 0)
    {
        return true;
    }

    /* Prüfe Header */
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        return false;
    }

    char line[256];
    bool is_extended = false;

    if (fgets(line, sizeof(line), file) != NULL)
    {
        if (strstr(line, "Extended Map Format") != NULL)
        {
            is_extended = true;
        }
    }

    fclose(file);
    return is_extended;
}

/*
 * =============================================================================
 * EXTENDED MAP LADEN
 * =============================================================================
 */

/**
 * Lädt eine erweiterte Map aus einer .emap-Datei.
 * Diese enthält Tile-IDs pro Layer für Multi-Layer-Rendering.
 */
static bool map_load_extended(Map *map, const char *filename)
{
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        fprintf(stderr, "Fehler: Kann Datei nicht öffnen: %s\n", filename);
        return false;
    }

    /* Map initialisieren */
    map->width = 0;
    map->height = 0;
    map->start_x = 1;
    map->start_y = 1;
    map->extended = true;
    map->collision = NULL;
    map->tileset_count = 0;
    map->layer_count = 0;
    map->tileset_path[0] = '\0';

    /* Alle Layer-Pointer auf NULL setzen */
    for (int i = 0; i < MAX_LAYERS; i++)
    {
        map->layers[i].tiles = NULL;
        map->layers[i].name[0] = '\0';
    }

    char line[4096];  /* Groß genug für eine Zeile mit 60 Tile-IDs */
    char current_section[64] = "";
    int current_row = 0;
    int current_layer = -1;
    bool in_collision = false;

    while (fgets(line, sizeof(line), file) != NULL)
    {
        /* Zeilenumbruch entfernen */
        int len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[--len] = '\0';  /* --len: erst len um 1 verkleinern, dann benutzen */
        }

        /* Leere Zeilen und Kommentare überspringen */
        if (len == 0 || line[0] == '#')
        {
            continue;
        }

        /* Header-Werte parsen.
         * Neu: strncmp vergleicht nur die ersten n Zeichen. line + 6 ist die Adresse des siebten Zeichens,
         * also direkt hinter "width=": Zeiger plus Zahl springt so viele Zeichen weiter. */
        if (strncmp(line, "width=", 6) == 0)
        {
            map->width = atoi(line + 6);
        }
        else if (strncmp(line, "height=", 7) == 0)
        {
            map->height = atoi(line + 7);
        }
        else if (strncmp(line, "start=", 6) == 0)
        {
            sscanf(line + 6, "%d,%d", &map->start_x, &map->start_y);
        }
        else if (strncmp(line, "tileset_path=", 13) == 0)
        {
            strncpy(map->tileset_path, line + 13, sizeof(map->tileset_path) - 1);
            map->tileset_path[sizeof(map->tileset_path) - 1] = '\0';
        }
        /* Tileset parsen: tileset,name,firstgid,image,columns */
        else if (strncmp(line, "tileset,", 8) == 0)
        {
            if (map->tileset_count < MAX_TILESETS)
            {
                TilesetInfo *ts = &map->tilesets[map->tileset_count];
                char *ptr = line + 8;

                /* Name */
                char *comma = strchr(ptr, ',');
                if (comma)
                {
                    int name_len = comma - ptr;
                    if (name_len >= (int)sizeof(ts->name)) name_len = sizeof(ts->name) - 1;
                    strncpy(ts->name, ptr, name_len);
                    ts->name[name_len] = '\0';
                    ptr = comma + 1;
                }

                /* firstgid */
                ts->firstgid = atoi(ptr);
                comma = strchr(ptr, ',');
                if (comma) ptr = comma + 1;

                /* image */
                comma = strchr(ptr, ',');
                if (comma)
                {
                    int img_len = comma - ptr;
                    if (img_len >= (int)sizeof(ts->image)) img_len = sizeof(ts->image) - 1;
                    strncpy(ts->image, ptr, img_len);
                    ts->image[img_len] = '\0';
                    ptr = comma + 1;
                }

                /* columns */
                ts->columns = atoi(ptr);

                map->tileset_count++;
            }
        }
        /* Section-Header erkennen */
        else if (line[0] == '[')
        {
            /* Section-Name extrahieren */
            char *end = strchr(line, ']');
            if (end)
            {
                int section_len = end - line - 1;
                if (section_len >= (int)sizeof(current_section))
                    section_len = sizeof(current_section) - 1;
                strncpy(current_section, line + 1, section_len);
                current_section[section_len] = '\0';
            }

            current_row = 0;

            if (strcmp(current_section, "collision") == 0)
            {
                in_collision = true;
                current_layer = -1;

                /* Collision-Array allokieren */
                if (map->width > 0 && map->height > 0 && map->collision == NULL)
                {
                    map->collision = (bool *)calloc(map->width * map->height, sizeof(bool));
                }
            }
            else
            {
                in_collision = false;

                /* Neuen Layer starten */
                if (map->layer_count < MAX_LAYERS)
                {
                    current_layer = map->layer_count;
                    MapLayer *layer = &map->layers[current_layer];
                    strncpy(layer->name, current_section, sizeof(layer->name) - 1);
                    layer->name[sizeof(layer->name) - 1] = '\0';

                    /* Tiles-Array allokieren */
                    if (map->width > 0 && map->height > 0)
                    {
                        layer->tiles = (int *)calloc(map->width * map->height, sizeof(int));
                    }

                    map->layer_count++;
                }
            }
        }
        /* Daten-Zeilen (CSV mit Tile-IDs) */
        else if (current_row < map->height)
        {
            if (in_collision && map->collision != NULL)
            {
                /* Collision-Daten parsen */
                char *ptr = line;
                int col = 0;
                while (*ptr && col < map->width)
                {
                    map->collision[current_row * map->width + col] = (atoi(ptr) != 0);
                    col++;

                    /* Zum nächsten Komma oder Ende */
                    while (*ptr && *ptr != ',') ptr++;
                    if (*ptr == ',') ptr++;
                }
                current_row++;
            }
            else if (current_layer >= 0 && map->layers[current_layer].tiles != NULL)
            {
                /* Layer-Daten parsen */
                int *tiles = map->layers[current_layer].tiles;
                char *ptr = line;
                int col = 0;
                while (*ptr && col < map->width)
                {
                    tiles[current_row * map->width + col] = atoi(ptr);
                    col++;

                    /* Zum nächsten Komma oder Ende */
                    while (*ptr && *ptr != ',') ptr++;
                    if (*ptr == ',') ptr++;
                }
                current_row++;
            }
        }
    }

    fclose(file);

    /* Validierung */
    if (map->width == 0 || map->height == 0)
    {
        fprintf(stderr, "Fehler: Extended Map ist leer oder ungültig\n");
        map_cleanup(map);
        return false;
    }

    /* Basis-Tiles für Kompatibilität füllen (alles Gras) */
    for (int y = 0; y < map->height && y < MAX_MAP_HEIGHT; y++)
    {
        for (int x = 0; x < map->width && x < MAX_MAP_WIDTH; x++)
        {
            map->tiles[y][x] = TILE_GRASS;
        }
    }

    printf("Extended Map geladen: %dx%d, %d Tilesets, %d Layer\n",
           map->width, map->height, map->tileset_count, map->layer_count);

    return true;
}

/*
 * =============================================================================
 * MAP LADEN (ASCII FORMAT)
 * =============================================================================
 */

/**
 * Lädt eine ASCII-Map aus einer Textdatei.
 *
 * Der Algorithmus:
 * 1. Datei öffnen
 * 2. Zeile für Zeile lesen
 * 3. Jedes Zeichen in der Zeile verarbeiten
 * 4. Bei 'S' die Startposition merken
 * 5. Breite und Höhe tracken
 *
 * WICHTIG: Die Datei sollte rechteckig sein (alle Zeilen gleich lang).
 * Kürzere Zeilen werden mit Wänden aufgefüllt.
 */
bool map_load(Map *map, const char *filename)
{
    /* Format erkennen und entsprechend laden */
    if (is_extended_format(filename))
    {
        return map_load_extended(map, filename);
    }

    /* ASCII-Format laden */
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        fprintf(stderr, "Fehler: Kann Datei nicht öffnen: %s\n", filename);
        return false;
    }

    /* Map initialisieren */
    map->width = 0;
    map->height = 0;
    map->start_x = 1;  /* Default-Startposition falls kein 'S' gefunden */
    map->start_y = 1;
    map->extended = false;
    map->collision = NULL;
    map->tileset_count = 0;
    map->layer_count = 0;
    map->tileset_path[0] = '\0';

    /* Initialisiere alle Tiles mit TILE_WALL (sicher) */
    for (int y = 0; y < MAX_MAP_HEIGHT; y++)
    {
        for (int x = 0; x < MAX_MAP_WIDTH; x++)
        {
            map->tiles[y][x] = TILE_WALL;
        }
    }

    /* Puffer für eine Zeile (großzügig dimensioniert) */
    char line[MAX_MAP_WIDTH + 2];  /* +2 für \n und \0 */

    int row = 0;

    /* WALK-BEGIN: map-load-ascii */
    /* Zeile für Zeile lesen */
    while (fgets(line, sizeof(line), file) != NULL && row < MAX_MAP_HEIGHT)
    {
        /* Zeilenlänge bestimmen (ohne \n) */
        int len = strlen(line);

        /* Zeilenumbruch entfernen falls vorhanden */
        if (len > 0 && line[len - 1] == '\n')
        {
            line[len - 1] = '\0';
            len--;
        }

        /* Carriage Return entfernen (Windows-Dateien) */
        if (len > 0 && line[len - 1] == '\r')
        {
            line[len - 1] = '\0';
            len--;
        }

        /* Leere Zeilen überspringen */
        if (len == 0)
        {
            continue;
        }

        /* Zu lange Zeilen kappen (mehr passt nicht ins Array) */
        if (len > MAX_MAP_WIDTH)
        {
            len = MAX_MAP_WIDTH;
        }

        /* Die längste Zeile bestimmt die Breite der Karte */
        if (len > map->width)
        {
            map->width = len;
        }

        /* Jedes Zeichen in der Zeile verarbeiten */
        for (int col = 0; col < len; col++)
        {
            char c = line[col];

            /* Startposition merken */
            if (c == 'S')
            {
                map->start_x = col;
                map->start_y = row;
            }

            /* Zeichen in TileType konvertieren */
            map->tiles[row][col] = char_to_tile(c);
        }

        row++;
    }
    /* WALK-END: map-load-ascii */

    map->height = row;

    /* Datei schließen */
    fclose(file);

    /* Validierung */
    if (map->width == 0 || map->height == 0)
    {
        fprintf(stderr, "Fehler: Map ist leer oder ungültig\n");
        return false;
    }

    return true;
}

/*
 * =============================================================================
 * TILE-ZUGRIFF
 * =============================================================================
 */

/**
 * Prüft ob ein Tile blockierend (solid) ist.
 *
 * WICHTIG: Koordinaten außerhalb der Map sind IMMER solid!
 * Das verhindert, dass der Spieler aus der Map herauslaufen kann.
 */
bool map_is_solid(Map *map, int x, int y)
{
    /* Außerhalb der Map? -> Blockiert */
    if (x < 0 || x >= map->width || y < 0 || y >= map->height)
    {
        return true;
    }

    /* Extended Format: Collision-Array verwenden */
    if (map->extended && map->collision != NULL)
    {
        return map->collision[y * map->width + x];
    }

    /* WALK-BEGIN: map-is-solid */
    /* ASCII Format: Tile-Typ prüfen */
    TileType tile = map->tiles[y][x];

    /* Begehbare Tiles */
    switch (tile)
    {
        case TILE_GRASS:
        case TILE_PATH:
        case TILE_FLOWER:
        case TILE_BRIDGE:
        case TILE_SAND:
        case TILE_DOOR:
            return false;  /* Nicht blockierend */

        default:
            return true;   /* Alle anderen blockieren */
    }
    /* WALK-END: map-is-solid */
}

/**
 * Gibt den Tile-Typ an einer Position zurück.
 *
 * Für ungültige Koordinaten wird TILE_WALL zurückgegeben.
 */
TileType map_get_tile(Map *map, int x, int y)
{
    /* Außerhalb der Map? -> Wand */
    if (x < 0 || x >= map->width || y < 0 || y >= map->height)
    {
        return TILE_WALL;
    }

    return map->tiles[y][x];
}

/*
 * =============================================================================
 * AUFRÄUMEN
 * =============================================================================
 */

/**
 * Gibt dynamisch allokierten Speicher der Map frei.
 */
void map_cleanup(Map *map)
{
    /* Extended Format: Dynamische Arrays freigeben */
    if (map->extended)
    {
        /* Collision-Array freigeben */
        if (map->collision != NULL)
        {
            free(map->collision);
            map->collision = NULL;
        }

        /* Layer-Arrays freigeben */
        for (int i = 0; i < map->layer_count; i++)
        {
            if (map->layers[i].tiles != NULL)
            {
                free(map->layers[i].tiles);
                map->layers[i].tiles = NULL;
            }
        }

        map->layer_count = 0;
        map->tileset_count = 0;
        map->extended = false;
    }
}
