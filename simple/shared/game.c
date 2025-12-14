/**
 * @file game.c
 * @brief Hauptspiellogik (Frontend-unabhaengig)
 *
 * Diese Datei enthaelt die gesamte Spiellogik, die von beiden Frontends
 * (raylib und ASCII) genutzt wird. Das ermoeglicht die Trennung von
 * Darstellung und Logik.
 *
 * - game_init() laedt die Map und positioniert den Spieler
 * - game_update() wird jeden Frame aufgerufen und verarbeitet Input
 */

#include <stdlib.h>
#include <stdio.h>
#include "game.h"
#include "entity.h"

/* ============================================================================
 * KONFIGURATION
 * ============================================================================ */

/* Pfad zur Map-Datei */
#define MAP_PATH "assets/maps/world.txt"
#define ENTITIES_PATH "data/entities.txt"

/* ============================================================================
 * FORWARD-DEKLARATIONEN
 * ============================================================================ */

/* Entity-System (aus entity_loader.c und interaction.c) */
extern bool load_entities(Node **entities, const char *filename);
extern void free_entity(void *entity);
extern void check_player_collision(Player *player, Node **entities);

/* ============================================================================
 * KAMERA-FUNKTIONEN
 * ============================================================================ */

/**
 * Zentriert die Kamera auf den Spieler.
 *
 * Die Berechnung:
 * 1. Berechne ideale Position (Spieler in der Mitte)
 * 2. Clampe an Map-Grenzen
 */
void camera_center_on(GameCamera *cam, Player *player, Map *map)
{
    int ideal_x = player->x - SCREEN_TILES_X / 2;
    int ideal_y = player->y - SCREEN_TILES_Y / 2;

    /* X-Position clampen */
    if (ideal_x < 0)
        cam->x = 0;
    else if (ideal_x > map->width - SCREEN_TILES_X)
        cam->x = map->width - SCREEN_TILES_X;
    else
        cam->x = ideal_x;

    /* Y-Position clampen */
    if (ideal_y < 0)
        cam->y = 0;
    else if (ideal_y > map->height - SCREEN_TILES_Y)
        cam->y = map->height - SCREEN_TILES_Y;
    else
        cam->y = ideal_y;

    /* Spezialfall: Map kleiner als Viewport */
    if (map->width < SCREEN_TILES_X) cam->x = 0;
    if (map->height < SCREEN_TILES_Y) cam->y = 0;
}

/* ============================================================================
 * SPIELINITIALISIERUNG
 * ============================================================================ */

/**
 * Initialisiert alle Spielkomponenten.
 *
 * Ablauf:
 * 1. Map aus Datei laden
 * 2. Spieler auf Startposition setzen
 * 3. Kamera auf Spieler zentrieren
 */
bool game_init(Game *game)
{
    /* Map laden */
    if (!map_load(&game->map, MAP_PATH))
    {
        fprintf(stderr, "Fehler: Konnte Map nicht laden: %s\n", MAP_PATH);
        return false;
    }

    printf("Map geladen: %dx%d Tiles\n", game->map.width, game->map.height);
    printf("Startposition: (%d, %d)\n", game->map.start_x, game->map.start_y);

    /* Spieler initialisieren */
    player_init(&game->player, game->map.start_x, game->map.start_y);

    /* Kamera auf Spieler zentrieren */
    game->camera.x = 0;
    game->camera.y = 0;
    camera_center_on(&game->camera, &game->player, &game->map);

    /* Entity-Liste initialisieren */
    game->entities = NULL;

    /*
     * =========================================================================
     * LIVE-CODING: Entities laden
     * =========================================================================
     *
     * Nach dem Live-Coding diese Zeile EINKOMMENTIEREN:
     */
    // load_entities(&game->entities, ENTITIES_PATH);

    game->running = true;

    return true;
}

/* ============================================================================
 * SPIELAKTUALISIERUNG
 * ============================================================================ */

/**
 * Aktualisiert den Spielzustand basierend auf Eingaben.
 *
 * Wird jeden Frame aufgerufen:
 * 1. Prueft Beenden/Neustart
 * 2. Verarbeitet Bewegung
 * 3. Aktualisiert Kamera
 */
void game_update(Game *game, Input input)
{
    /* Beenden-Taste */
    if (input.quit)
    {
        game->running = false;
        return;
    }

    /* Game Over? */
    if (!game->player.alive)
    {
        if (input.restart)
        {
            /* Alte Entities freigeben */
            Node *curr = game->entities;
            while (curr != NULL)
            {
                free_entity(curr->data);
                curr = curr->next;
            }
            free_list(&game->entities);

            game_init(game);
        }
        return;
    }

    /* Bewegungseingaben (nur eine Richtung pro Frame) */
    int dx = 0, dy = 0;

    if (input.up)         dy = -1;
    else if (input.down)  dy = 1;
    else if (input.left)  dx = -1;
    else if (input.right) dx = 1;

    /* Spieler bewegen */
    if (dx != 0 || dy != 0)
    {
        player_move(&game->player, &game->map, dx, dy);
        camera_center_on(&game->camera, &game->player, &game->map);

        /* Kollision mit Items/Gegnern pruefen */
        check_player_collision(&game->player, &game->entities);
    }
}

/* ============================================================================
 * AUFRAEUMEN
 * ============================================================================ */

/**
 * Gibt alle Spielressourcen frei.
 */
void game_cleanup(Game *game)
{
    /* Entities freigeben */
    Node *curr = game->entities;
    while (curr != NULL)
    {
        free_entity(curr->data);
        curr = curr->next;
    }
    free_list(&game->entities);

    printf("Spiel beendet.\n");
}
