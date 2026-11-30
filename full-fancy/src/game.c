/**
 * @file game.c
 * @brief Hauptspiellogik (Frontend-unabhaengig) - Full Version
 *
 * Diese Datei enthaelt die gesamte Spiellogik mit allen Features:
 * - Quest-System
 * - Dialog-System
 * - Gegner-KI (Verhalten per Funktionspointer, siehe enemy_ai.c)
 * - Partikel-Effekte (siehe particle.c)
 */

#include <stdlib.h>
#include <stdio.h>
#include "game.h"
#include "entity.h"
#include "dialog.h"
#include "enemy_ai.h"
#include "particle.h"

/* ============================================================================
 * KONFIGURATION
 * ============================================================================ */

/* WALK-BEGIN: map-path */
/* Pfad zur Map-Datei (per -DMAP_PATH='"..."' beim Compilieren ueberschreibbar) */
#ifndef MAP_PATH
#define MAP_PATH "../assets/maps/samplemap.emap"
#endif
#ifndef ENTITIES_PATH
#define ENTITIES_PATH "data/entities.txt"
#endif
/* WALK-END: map-path */

/* ============================================================================
 * FORWARD-DEKLARATIONEN
 * ============================================================================ */

extern bool load_entities(Node **entities, const char *filename);
extern void free_entity(void *entity);
extern void check_player_collision(Player *player, Node **entities, Node **particles);
extern void player_attack(Player *player, Map *map, Node **entities, Node **particles);
extern void quest_init(Node *entities);
extern void dialog_init(void);
extern void dialog_update(void);
extern bool dialog_interact_npc(Entity *npc, Player *player);
extern void audio_play_music(const char *name);

/* WALK-BEGIN: is-npc-at */
/**
 * Prueft ob ein NPC an der Position steht (blockiert Bewegung).
 */
static bool is_npc_at(Node *entities, int x, int y)
{
    Node *curr = entities;
    while (curr != NULL)
    {
        Entity *e = (Entity *)curr->data;
        if (e->type == ENTITY_NPC && e->x == x && e->y == y)
        {
            return true;
        }
        curr = curr->next;
    }
    return false;
}
/* WALK-END: is-npc-at */

/* ============================================================================
 * KAMERA-FUNKTIONEN
 * ============================================================================ */

/**
 * Zentriert die Kamera auf den Spieler.
 */
void camera_center_on(GameCamera *cam, Player *player, Map *map)
{
    int ideal_x = player->x - SCREEN_TILES_X / 2;
    int ideal_y = player->y - SCREEN_TILES_Y / 2;

    if (ideal_x < 0)
        cam->x = 0;
    else if (ideal_x > map->width - SCREEN_TILES_X)
        cam->x = map->width - SCREEN_TILES_X;
    else
        cam->x = ideal_x;

    if (ideal_y < 0)
        cam->y = 0;
    else if (ideal_y > map->height - SCREEN_TILES_Y)
        cam->y = map->height - SCREEN_TILES_Y;
    else
        cam->y = ideal_y;

    if (map->width < SCREEN_TILES_X) cam->x = 0;
    if (map->height < SCREEN_TILES_Y) cam->y = 0;
}

/* ============================================================================
 * SPIELINITIALISIERUNG
 * ============================================================================ */

bool game_init(Game *game)
{
    /* WALK-BEGIN: game-init-load */
    if (!map_load(&game->map, MAP_PATH))
    {
        fprintf(stderr, "Fehler: Konnte Map nicht laden: %s\n", MAP_PATH);
        return false;
    }

    printf("Map geladen: %dx%d Tiles\n", game->map.width, game->map.height);
    printf("Startposition: (%d, %d)\n", game->map.start_x, game->map.start_y);

    player_init(&game->player, game->map.start_x, game->map.start_y);

    game->camera.x = 0;
    game->camera.y = 0;
    camera_center_on(&game->camera, &game->player, &game->map);

    game->entities = NULL;
    game->particles = NULL;

    if (!load_entities(&game->entities, ENTITIES_PATH))
    {
        printf("Hinweis: Keine Entities geladen\n");
    }
    /* WALK-END: game-init-load */

    quest_init(game->entities);
    dialog_init();

    game->running = true;
    game->victory = false;

    return true;
}

/* ============================================================================
 * SPIELAKTUALISIERUNG
 * ============================================================================ */

void game_update(Game *game, Input input)
{
    if (input.quit)
    {
        game->running = false;
        return;
    }

    /*
     * Partikel bewegen sich in JEDEM Frame weiter - auch auf dem
     * Game-Over- und Sieg-Bildschirm. Deshalb steht das hier oben,
     * vor den return-Anweisungen.
     */
    particles_update(&game->particles);

    /* Sieg: Konfetti regnen lassen */
    if (game_victory)
    {
        particles_confetti(&game->particles, game->camera.x, game->camera.y, SCREEN_TILES_X);
    }

    bool needs_restart = !game->player.alive || game_victory;

    if (needs_restart)
    {
        if (input.restart)
        {
            Node *curr = game->entities;
            while (curr != NULL)
            {
                free_entity(curr->data);
                curr = curr->next;
            }
            free_list(&game->entities);
            particles_free_all(&game->particles);

            game_victory = false;
            audio_play_music("overworld");

            game_init(game);
        }
        return;
    }

    /* Laufender Schwerthieb: Timer runterzählen */
    if (game->player.attack_timer > 0)
    {
        game->player.attack_timer--;
    }

    /* WALK-BEGIN: game-update-move */
    int dx = 0, dy = 0;

    if (input.up)         dy = -1;
    else if (input.down)  dy = 1;
    else if (input.left)  dx = -1;
    else if (input.right) dx = 1;

    if (dx != 0 || dy != 0)
    {
        int target_x = game->player.x + dx;
        int target_y = game->player.y + dy;

        if (is_npc_at(game->entities, target_x, target_y))
        {
            if (dy < 0) game->player.facing = DIR_UP;
            else if (dy > 0) game->player.facing = DIR_DOWN;
            else if (dx < 0) game->player.facing = DIR_LEFT;
            else if (dx > 0) game->player.facing = DIR_RIGHT;
        }
        else
        {
            /* Alte Position merken, um zu sehen, ob der Schritt geklappt hat */
            int old_x = game->player.x;
            int old_y = game->player.y;

            player_move(&game->player, &game->map, dx, dy);

            /* Wirklich bewegt? Dann eine kleine Staubwolke hinterlassen */
            if (game->player.x != old_x || game->player.y != old_y)
            {
                particles_dust(&game->particles, old_x, old_y);
            }
        }

        camera_center_on(&game->camera, &game->player, &game->map);
        check_player_collision(&game->player, &game->entities, &game->particles);
    }
    /* WALK-END: game-update-move */

    update_enemies(game->entities, &game->map, game->player.x, game->player.y);
    check_player_collision(&game->player, &game->entities, &game->particles);

    if (input.action)
    {
        int target_x = game->player.x;
        int target_y = game->player.y;

        switch (game->player.facing)
        {
            case DIR_UP:    target_y--; break;
            case DIR_DOWN:  target_y++; break;
            case DIR_LEFT:  target_x--; break;
            case DIR_RIGHT: target_x++; break;
        }

        /* Steht vor dem Spieler ein NPC? Dann sprechen ... */
        bool talked = false;
        Node *curr = game->entities;
        while (curr != NULL)
        {
            Entity *e = (Entity *)curr->data;
            if (e->type == ENTITY_NPC && e->x == target_x && e->y == target_y)
            {
                dialog_interact_npc(e, &game->player);
                talked = true;
                break;
            }
            curr = curr->next;
        }

        /* ... sonst mit dem Schwert zuschlagen (siehe interaction.c) */
        if (!talked)
        {
            player_attack(&game->player, &game->map, &game->entities, &game->particles);
        }
    }
}

/* ============================================================================
 * AUFRAEUMEN
 * ============================================================================ */

/* WALK-BEGIN: game-cleanup */
void game_cleanup(Game *game)
{
    Node *curr = game->entities;
    while (curr != NULL)
    {
        free_entity(curr->data);
        curr = curr->next;
    }
    free_list(&game->entities);

    particles_free_all(&game->particles);

    map_cleanup(&game->map);

    printf("Spiel beendet.\n");
}
/* WALK-END: game-cleanup */
