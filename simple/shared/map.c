/**
 * @file map.c
 * @brief Map-Laden und -Zugriff
 *
 * Diese Datei implementiert das Laden von Maps aus Textdateien
 * und Hilfsfunktionen fuer den Zugriff auf Tile-Daten.
 *
 * - map_load() zeigt grundlegende Datei-Operationen in C
 * - Die Fehlerbehandlung ist bewusst einfach gehalten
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
 *
 * @param c Das Zeichen aus der Map-Datei
 * @return Der entsprechende TileType
 */
static TileType char_to_tile(char c)
{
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

        default:
            /* Unbekannte Zeichen werden zu Wand (sicher) */
            return TILE_WALL;
    }
}

/*
 * =============================================================================
 * MAP LADEN
 * =============================================================================
 */

/**
 * Laedt eine Map aus einer Textdatei.
 *
 * Der Algorithmus:
 * 1. Datei oeffnen
 * 2. Zeile fuer Zeile lesen
 * 3. Jedes Zeichen in der Zeile verarbeiten
 * 4. Bei 'S' die Startposition merken
 * 5. Breite und Hoehe tracken
 */
bool map_load(Map *map, const char *filename)
{
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        fprintf(stderr, "Fehler: Kann Datei nicht oeffnen: %s\n", filename);
        return false;
    }

    /* Map initialisieren */
    map->width = 0;
    map->height = 0;
    map->start_x = 1;  /* Default-Startposition falls kein 'S' gefunden */
    map->start_y = 1;

    /* Initialisiere alle Tiles mit TILE_WALL (sicher) */
    for (int y = 0; y < MAX_MAP_HEIGHT; y++)
    {
        for (int x = 0; x < MAX_MAP_WIDTH; x++)
        {
            map->tiles[y][x] = TILE_WALL;
        }
    }

    /* Puffer fuer eine Zeile */
    char line[MAX_MAP_WIDTH + 2];  /* +2 fuer \n und \0 */

    int row = 0;

    /* Zeile fuer Zeile lesen */
    while (fgets(line, sizeof(line), file) != NULL && row < MAX_MAP_HEIGHT)
    {
        /* Zeilenlaenge bestimmen (ohne \n) */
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

        /* Leere Zeilen ueberspringen */
        if (len == 0)
        {
            continue;
        }

        /* Maximale Breite tracken */
        if (len > map->width)
        {
            map->width = len;
        }

        /* Breite auf Maximum begrenzen */
        if (len > MAX_MAP_WIDTH)
        {
            len = MAX_MAP_WIDTH;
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

    map->height = row;

    /* Datei schliessen */
    fclose(file);

    /* Validierung */
    if (map->width == 0 || map->height == 0)
    {
        fprintf(stderr, "Fehler: Map ist leer oder ungueltig\n");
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
 * Prueft ob ein Tile blockierend (solid) ist.
 *
 * WICHTIG: Koordinaten ausserhalb der Map sind IMMER solid!
 */
bool map_is_solid(Map *map, int x, int y)
{
    /* Ausserhalb der Map? -> Blockiert */
    if (x < 0 || x >= map->width || y < 0 || y >= map->height)
    {
        return true;
    }

    TileType tile = map->tiles[y][x];

    /* Nur Gras ist begehbar */
    return (tile != TILE_GRASS);
}

/**
 * Gibt den Tile-Typ an einer Position zurueck.
 */
TileType map_get_tile(Map *map, int x, int y)
{
    /* Ausserhalb der Map? -> Wand */
    if (x < 0 || x >= map->width || y < 0 || y >= map->height)
    {
        return TILE_WALL;
    }

    return map->tiles[y][x];
}
