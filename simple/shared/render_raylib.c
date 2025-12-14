/**
 * @file render_raylib.c
 * @brief raylib-Grafik-Frontend (Simple Version)
 *
 * Dieses Frontend rendert das Spiel mit der raylib-Bibliothek.
 * Es zeigt 32x32 Pixel Sprites in einem Fenster.
 *
 * VORAUSSETZUNG: raylib muss installiert sein.
 * - macOS: brew install raylib
 * - Linux: apt install libraylib-dev
 */

#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "game.h"
#include "entity.h"
#include "list.h"

#ifdef USE_RAYLIB_AUDIO
#include "audio.h"
#endif

/*
 * =============================================================================
 * KONSTANTEN
 * =============================================================================
 */

#define WINDOW_WIDTH  (SCREEN_TILES_X * TILE_SIZE)
#define WINDOW_HEIGHT (SCREEN_TILES_Y * TILE_SIZE)

#define GFX_PATH "../gfx/"
#define TILESET_PATH GFX_PATH "Pipoya RPG Tileset 32x32/"
#define CHAR_PATH GFX_PATH "PIPOYA FREE RPG Character Sprites NEKONIN/"

#define CHAR_SPRITE_WIDTH 32
#define CHAR_SPRITE_HEIGHT 32
#define CHAR_FRAMES_PER_DIR 3

/*
 * =============================================================================
 * SPRITES / TEXTUREN
 * =============================================================================
 */

static Texture2D tex_tileset;
static Texture2D tex_grass;
static Texture2D tex_water;
static Texture2D tex_player_sheet;
static Texture2D tex_npc[5];
static Texture2D tex_enemy;

static int anim_frame = 0;
static int anim_counter = 0;

static bool player_is_moving = false;
static int player_idle_counter = 0;

static RenderTexture2D render_target;
static bool textures_loaded = false;

static Font game_font;
static bool font_loaded = false;

#define FONT_PATH GFX_PATH "monogram.ttf"
#define FONT_SIZE 96

/*
 * =============================================================================
 * HILFSFUNKTIONEN
 * =============================================================================
 */

static Texture2D load_texture_safe(const char *path)
{
    if (!FileExists(path))
    {
        printf("Hinweis: Textur nicht gefunden: %s\n", path);
        return (Texture2D){0};
    }
    Texture2D tex = LoadTexture(path);
    if (tex.id == 0)
    {
        printf("Warnung: Konnte Textur nicht laden: %s\n", path);
    }
    return tex;
}

static void draw_text(const char *text, int x, int y, int size, Color color)
{
    if (font_loaded && game_font.glyphCount > 0)
    {
        float spacing = (float)size / 10.0f;
        DrawTextEx(game_font, text, (Vector2){(float)x, (float)y}, (float)size, spacing, color);
    }
    else
    {
        DrawText(text, x, y, size, color);
    }
}

static void draw_fallback_tile(int x, int y, Color color)
{
    DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, color);
    DrawRectangleLines(x, y, TILE_SIZE, TILE_SIZE,
                       (Color){color.r / 2, color.g / 2, color.b / 2, 255});
}

static void draw_fallback_player(int x, int y, Direction facing, bool has_sword)
{
    Color color = has_sword ? (Color){0, 200, 200, 255} : YELLOW;
    int cx = x + TILE_SIZE / 2;
    int cy = y + TILE_SIZE / 2;
    int size = TILE_SIZE / 2 - 2;

    Vector2 v1, v2, v3;

    switch (facing)
    {
        case DIR_UP:
            v1 = (Vector2){cx, cy - size};
            v2 = (Vector2){cx - size, cy + size};
            v3 = (Vector2){cx + size, cy + size};
            break;
        case DIR_DOWN:
            v1 = (Vector2){cx, cy + size};
            v2 = (Vector2){cx - size, cy - size};
            v3 = (Vector2){cx + size, cy - size};
            break;
        case DIR_LEFT:
            v1 = (Vector2){cx - size, cy};
            v2 = (Vector2){cx + size, cy - size};
            v3 = (Vector2){cx + size, cy + size};
            break;
        case DIR_RIGHT:
            v1 = (Vector2){cx + size, cy};
            v2 = (Vector2){cx - size, cy - size};
            v3 = (Vector2){cx - size, cy + size};
            break;
    }

    DrawTriangle(v1, v2, v3, color);
}

static Rectangle get_char_sprite_rect(Direction direction, int frame)
{
    int row;
    switch (direction)
    {
        case DIR_DOWN:  row = 0; break;
        case DIR_LEFT:  row = 1; break;
        case DIR_RIGHT: row = 2; break;
        case DIR_UP:    row = 3; break;
        default:        row = 0; break;
    }

    return (Rectangle){
        frame * CHAR_SPRITE_WIDTH,
        row * CHAR_SPRITE_HEIGHT,
        CHAR_SPRITE_WIDTH,
        CHAR_SPRITE_HEIGHT
    };
}

static void load_all_sprites(void)
{
    printf("Lade Sprites aus gfx/...\n");

    tex_tileset = load_texture_safe(TILESET_PATH "[Base]BaseChip_pipo.png");
    tex_grass = load_texture_safe(TILESET_PATH "[A]_type1/[A]Grass1_pipo.png");
    tex_water = load_texture_safe(TILESET_PATH "[A]_type1/[A]Water1_pipo.png");

    tex_player_sheet = load_texture_safe(CHAR_PATH "pipo-nekonin001.png");

    tex_npc[0] = load_texture_safe(CHAR_PATH "pipo-nekonin016.png");
    tex_npc[1] = load_texture_safe(CHAR_PATH "pipo-nekonin007.png");
    tex_npc[2] = load_texture_safe(CHAR_PATH "pipo-nekonin009.png");
    tex_npc[3] = load_texture_safe(CHAR_PATH "pipo-nekonin005.png");
    tex_npc[4] = load_texture_safe(CHAR_PATH "pipo-nekonin003.png");

    tex_enemy = load_texture_safe(CHAR_PATH "pipo-nekonin015.png");

    textures_loaded = true;
    printf("Sprites geladen.\n");

    if (FileExists(FONT_PATH))
    {
        game_font = LoadFontEx(FONT_PATH, FONT_SIZE, NULL, 0);
        SetTextureFilter(game_font.texture, TEXTURE_FILTER_POINT);
        font_loaded = true;
        printf("Monogram-Font geladen.\n");
    }
    else
    {
        game_font = GetFontDefault();
        SetTextureFilter(game_font.texture, TEXTURE_FILTER_POINT);
        font_loaded = true;
    }
}

static void unload_all_sprites(void)
{
    if (!textures_loaded) return;

    if (tex_tileset.id != 0) UnloadTexture(tex_tileset);
    if (tex_grass.id != 0) UnloadTexture(tex_grass);
    if (tex_water.id != 0) UnloadTexture(tex_water);
    if (tex_player_sheet.id != 0) UnloadTexture(tex_player_sheet);

    for (int i = 0; i < 5; i++)
    {
        if (tex_npc[i].id != 0) UnloadTexture(tex_npc[i]);
    }

    if (tex_enemy.id != 0) UnloadTexture(tex_enemy);

    if (font_loaded && game_font.texture.id != 0)
    {
        UnloadFont(game_font);
        font_loaded = false;
    }

    textures_loaded = false;
}

/*
 * =============================================================================
 * TILE-RENDERING
 * =============================================================================
 */

static void draw_tile(TileType tile, int screen_x, int screen_y)
{
    int px = screen_x * TILE_SIZE;
    int py = screen_y * TILE_SIZE;
    Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };
    Rectangle grass_src = { 0, 128, 32, 32 };

    switch (tile)
    {
        case TILE_GRASS:
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){34, 139, 34, 255});
            return;

        case TILE_WATER:
            if (tex_water.id != 0)
                DrawTexturePro(tex_water, (Rectangle){224, 128, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){65, 105, 225, 255});
            return;

        case TILE_WALL:
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){0, 576, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, GRAY);
            return;

        case TILE_TREE:
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){64, 0, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){0, 100, 0, 255});
            return;

        default:
            draw_fallback_tile(px, py, MAGENTA);
            return;
    }
}

static void draw_player(Player *player, int screen_x, int screen_y)
{
    int px = screen_x * TILE_SIZE;
    int py = screen_y * TILE_SIZE;

    if (!player->alive)
    {
        DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, RED);
        DrawLine(px, py, px + TILE_SIZE, py + TILE_SIZE, BLACK);
        DrawLine(px + TILE_SIZE, py, px, py + TILE_SIZE, BLACK);
        return;
    }

    if (tex_player_sheet.id != 0)
    {
        int frame = player_is_moving ? anim_frame : 1;
        Rectangle src = get_char_sprite_rect(player->facing, frame);
        Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };
        Color tint = player->has_sword ? (Color){150, 255, 255, 255} : WHITE;
        DrawTexturePro(tex_player_sheet, src, dest, (Vector2){0, 0}, 0, tint);
    }
    else
    {
        draw_fallback_player(px, py, player->facing, player->has_sword);
    }
}

static void draw_entity(Entity *entity, int screen_x, int screen_y)
{
    int px = screen_x * TILE_SIZE;
    int py = screen_y * TILE_SIZE;
    Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };

    Texture2D *sheet = NULL;
    Color fallback_color = MAGENTA;

    switch (entity->type)
    {
        case ENTITY_NPC:
            {
                int npc_idx = 0;
                if (strstr(entity->sprite, "npc1") != NULL) npc_idx = 0;
                else if (strstr(entity->sprite, "npc2") != NULL) npc_idx = 1;
                else if (strstr(entity->sprite, "npc3") != NULL) npc_idx = 2;
                else if (strstr(entity->sprite, "npc4") != NULL) npc_idx = 3;
                else npc_idx = 4;

                if (tex_npc[npc_idx].id != 0) sheet = &tex_npc[npc_idx];
            }
            fallback_color = BLUE;
            break;

        case ENTITY_ENEMY:
            if (tex_enemy.id != 0) sheet = &tex_enemy;
            fallback_color = RED;
            break;

        case ENTITY_ITEM:
            if (strstr(entity->sprite, "sword") != NULL)
                fallback_color = GOLD;
            else
                fallback_color = YELLOW;
            break;
    }

    if (sheet != NULL && sheet->id != 0)
    {
        int frame = (entity->type == ENTITY_NPC) ? 1 : anim_frame;
        Rectangle src = get_char_sprite_rect(DIR_DOWN, frame);
        DrawTexturePro(*sheet, src, dest, (Vector2){0, 0}, 0, WHITE);
    }
    else
    {
        draw_fallback_tile(px, py, fallback_color);
        const char *symbol = "?";
        switch (entity->type)
        {
            case ENTITY_NPC:   symbol = "N"; break;
            case ENTITY_ENEMY: symbol = "!"; break;
            case ENTITY_ITEM:  symbol = "*"; break;
        }
        DrawText(symbol, px + TILE_SIZE/2 - 4, py + TILE_SIZE/2 - 8, 20, WHITE);
    }
}

/*
 * =============================================================================
 * RENDER-INTERFACE IMPLEMENTATION
 * =============================================================================
 */

void render_init(void)
{
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Retro RPG - Simple");

    render_target = LoadRenderTexture(WINDOW_WIDTH, WINDOW_HEIGHT);
    SetTextureFilter(render_target.texture, TEXTURE_FILTER_POINT);

    SetTargetFPS(60);
    load_all_sprites();

#ifdef USE_RAYLIB_AUDIO
    audio_init();
    audio_play_music("overworld");
#endif

    printf("raylib initialisiert: %dx%d\n", WINDOW_WIDTH, WINDOW_HEIGHT);
    printf("Druecke F fuer Vollbild, M fuer Musik an/aus\n");
}

void render_frame(Game *game)
{
#ifdef USE_RAYLIB_AUDIO
    audio_update();
#endif

    anim_counter++;
    if (anim_counter >= 15)
    {
        anim_counter = 0;
        anim_frame = (anim_frame + 1) % CHAR_FRAMES_PER_DIR;
    }

    int screen_w = GetScreenWidth();
    int screen_h = GetScreenHeight();
    float scale_x = (float)screen_w / WINDOW_WIDTH;
    float scale_y = (float)screen_h / WINDOW_HEIGHT;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;
    int offset_x = (screen_w - (int)(WINDOW_WIDTH * scale)) / 2;
    int offset_y = (screen_h - (int)(WINDOW_HEIGHT * scale)) / 2;

    BeginTextureMode(render_target);
    ClearBackground(BLACK);

    /* 1. Map rendern */
    for (int y = 0; y < SCREEN_TILES_Y; y++)
    {
        for (int x = 0; x < SCREEN_TILES_X; x++)
        {
            int world_x = game->camera.x + x;
            int world_y = game->camera.y + y;
            TileType tile = map_get_tile(&game->map, world_x, world_y);
            draw_tile(tile, x, y);
        }
    }

    /* 2. Entities rendern */
    Node *curr = game->entities;
    while (curr != NULL)
    {
        Entity *e = (Entity *)curr->data;
        int screen_x = e->x - game->camera.x;
        int screen_y = e->y - game->camera.y;

        if (screen_x >= 0 && screen_x < SCREEN_TILES_X &&
            screen_y >= 0 && screen_y < SCREEN_TILES_Y)
        {
            draw_entity(e, screen_x, screen_y);
        }
        curr = curr->next;
    }

    /* 3. Spieler rendern */
    int player_screen_x = game->player.x - game->camera.x;
    int player_screen_y = game->player.y - game->camera.y;
    draw_player(&game->player, player_screen_x, player_screen_y);

    /* 4. UI/Status */
    if (!game->player.alive)
    {
        DrawRectangle(0, WINDOW_HEIGHT/2 - 40, WINDOW_WIDTH, 80, (Color){0, 0, 0, 200});
        draw_text("GAME OVER", WINDOW_WIDTH/2 - 120, WINDOW_HEIGHT/2 - 30, 48, RED);
        draw_text("Druecke R zum Neustarten", WINDOW_WIDTH/2 - 180, WINDOW_HEIGHT/2 + 25, 28, WHITE);
    }
    else
    {
        DrawRectangle(0, WINDOW_HEIGHT - 55, WINDOW_WIDTH, 55, (Color){0, 0, 0, 150});

        int x_offset = 20;
        if (game->player.has_sword)
        {
            draw_text("[Schwert]", x_offset, WINDOW_HEIGHT - 42, 32, (Color){100, 200, 255, 255});
            x_offset += 160;
        }

        char kills_text[32];
        snprintf(kills_text, sizeof(kills_text), "Siege: %d", game->player.kills);
        draw_text(kills_text, WINDOW_WIDTH - 150, WINDOW_HEIGHT - 42, 32, (Color){255, 100, 100, 255});
    }

    EndTextureMode();

    BeginDrawing();
    ClearBackground(BLACK);

    Rectangle src = { 0, 0, WINDOW_WIDTH, -WINDOW_HEIGHT };
    Rectangle dest = { offset_x, offset_y, WINDOW_WIDTH * scale, WINDOW_HEIGHT * scale };
    DrawTexturePro(render_target.texture, src, dest, (Vector2){0, 0}, 0, WHITE);

    DrawFPS(10, 10);
    EndDrawing();
}

void render_cleanup(void)
{
#ifdef USE_RAYLIB_AUDIO
    audio_cleanup();
#endif
    UnloadRenderTexture(render_target);
    unload_all_sprites();
    CloseWindow();
    printf("raylib beendet.\n");
}

static int move_cooldown = 0;
#define MOVE_DELAY 8

Input get_input(void)
{
    Input input = {false, false, false, false, false, false, false};

    if (WindowShouldClose())
    {
        input.quit = true;
        return input;
    }

    if (IsKeyPressed(KEY_F))
    {
        if (IsWindowFullscreen())
        {
            ToggleFullscreen();
            SetWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
        }
        else
        {
            int monitor = GetCurrentMonitor();
            SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
            ToggleFullscreen();
        }
    }

#ifdef USE_RAYLIB_AUDIO
    if (IsKeyPressed(KEY_M))
    {
        audio_set_enabled(!audio_is_enabled());
    }
#endif

    if (move_cooldown > 0) move_cooldown--;

    if (move_cooldown == 0)
    {
        bool moved = false;

        if (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP))
        {
            input.up = true;
            move_cooldown = MOVE_DELAY;
            moved = true;
        }
        else if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
        {
            input.down = true;
            move_cooldown = MOVE_DELAY;
            moved = true;
        }
        else if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT))
        {
            input.left = true;
            move_cooldown = MOVE_DELAY;
            moved = true;
        }
        else if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT))
        {
            input.right = true;
            move_cooldown = MOVE_DELAY;
            moved = true;
        }

        if (moved)
        {
#ifdef USE_RAYLIB_AUDIO
            audio_play_sfx("step");
#endif
            player_is_moving = true;
            player_idle_counter = 10;
        }
    }

    if (player_idle_counter > 0)
        player_idle_counter--;
    else
        player_is_moving = false;

    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))
    {
        input.action = true;
    }

    if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_ESCAPE))
    {
        input.quit = true;
    }
    if (IsKeyPressed(KEY_R))
    {
        input.restart = true;
    }

    return input;
}
