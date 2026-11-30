/**
 * @file render_raylib.c
 * @brief raylib-Grafik-Frontend - Full Version
 *
 * Dieses Frontend rendert das Spiel mit der raylib-Bibliothek.
 * Es zeigt hübsche 32x32 Pixel Sprites in einem Fenster.
 *
 * Features der Full-Version:
 * - Dialog-System mit Textbox
 * - Victory-Screen bei Quest-Abschluss
 * - Autotiling für Wasser
 * - Extended Map Support (.emap)
 * - SPACE-Hinweis über NPCs
 * - Partikel-Effekte (Staub, Funken, Glitzern, Konfetti)
 * - Baumkronen und Dächer werden ÜBER den Figuren gezeichnet (Tiefe)
 * - HUD mit Item-Icons aus dem Tileset
 */

#include <math.h>   /* sinf() für das Schweben der Items */

#include <stdio.h>
#include <string.h>
#include "raylib.h"
#include "game.h"
#include "entity.h"
#include "list.h"
#include "dialog.h"
#include "particle.h"

#ifdef USE_RAYLIB_AUDIO
#include "audio.h"
#endif

/*
 * =============================================================================
 * KONSTANTEN
 * =============================================================================
 */

/** Fensterbreite in Pixeln */
#define WINDOW_WIDTH  (SCREEN_TILES_X * TILE_SIZE)

/** Fensterhöhe in Pixeln */
#define WINDOW_HEIGHT (SCREEN_TILES_Y * TILE_SIZE)

/** Pfad zu den Sprite-Dateien */
#define GFX_PATH "../gfx/"
#define TILESET_PATH GFX_PATH "Pipoya RPG Tileset 32x32/"
#define CHAR_PATH GFX_PATH "PIPOYA FREE RPG Character Sprites NEKONIN/"
#define HEALTH_PATH GFX_PATH "Pixel Health Pack/"

/** Sprite-Größen */
#define CHAR_SPRITE_WIDTH 32
#define CHAR_SPRITE_HEIGHT 32
#define CHAR_FRAMES_PER_DIR 3
#define CHAR_DIRECTIONS 4

/*
 * =============================================================================
 * SPRITES / TEXTUREN
 * =============================================================================
 */

/** Base Tileset (enthält alle Tile-Grafiken) */
static Texture2D tex_tileset;

/** Separate Tile-Texturen für bessere Qualität */
static Texture2D tex_grass;
static Texture2D tex_water;
static Texture2D tex_dirt;
static Texture2D tex_flower;

/** Tile-Positionen im Tileset (Rectangle für DrawTexturePro) */
static Rectangle tile_rects[4];  /* GRASS, WALL, TREE, WATER */

/** Spieler-Spritesheet */
static Texture2D tex_player_sheet;

/** NPC-Spritesheets (verschiedene Charaktere für jeden NPC) */
static Texture2D tex_npc[5];  /* npc1-4 + Reserve */

/** Gegner-Spritesheets (eins pro Gegner-Art) */
static Texture2D tex_enemy;          /* "slime": wandert zufällig */
static Texture2D tex_enemy_bat;      /* "bat": verfolgt den Spieler */
static Texture2D tex_enemy_pumpkin;  /* "pumpkin": patrouilliert */

/*
 * Item-Icons im Base-Tileset ([Base]BaseChip_pipo.png).
 * Angegeben als Ausschnitt (x, y, Breite, Höhe) in Pixeln.
 * Ein Tile ist 32x32, also: x = Spalte * 32, y = Zeile * 32.
 */
static const Rectangle ICON_SWORD   = { 4 * 32, 132 * 32, 32, 32 };
static const Rectangle ICON_KEY     = { 7 * 32, 131 * 32, 32, 32 };
static const Rectangle ICON_AMULET  = { 0 * 32, 126 * 32, 32, 32 };
static const Rectangle ICON_SKULL   = { 6 * 32, 131 * 32, 32, 32 };


/** Hearts für Leben-Anzeige */
static Texture2D tex_hearts;

/** Animation-Timer */
static int anim_frame = 0;
static int anim_counter = 0;

/** Spieler-Bewegungsstatus für Idle-Animation */
static bool player_is_moving = false;
static int player_idle_counter = 0;

/** RenderTexture für Skalierung (Vollbild) */
static RenderTexture2D render_target;

/** Flag ob Texturen geladen wurden */
static bool textures_loaded = false;

/** Monogram Bitmap-Font für Pixel-Art Look */
static Font game_font;
static bool font_loaded = false;

/** Debug-Modus: Zeigt Collision-Overlay und Koordinaten (Toggle mit C-Taste) */
static bool debug_collision = false;

/** Font-Pfad (TTF für bessere Qualität) */
#define FONT_PATH GFX_PATH "monogram.ttf"
#define FONT_SIZE 96  /* Sehr große Basis für scharfes Pixel-Rendering */

/*
 * =============================================================================
 * EXTENDED MAP RENDERING (Multi-Layer mit Tile-IDs aus .emap)
 * =============================================================================
 */

/* Forward declaration */
static Texture2D load_texture_safe(const char *path);

/** Tile-Größe in den TMX/Tileset-Dateien (immer 32x32) */
#define TILESET_TILE_SIZE 32

/** Texturen für Extended Map Tilesets */
static Texture2D extended_tilesets[MAX_TILESETS];
static int extended_tileset_count = 0;

/** Flag ob Extended-Map-Texturen geladen wurden */
static bool extended_map_loaded = false;

/** Zeiger auf die Map-Struktur für Tileset-Lookup */
static Map *current_extended_map = NULL;

/*
 * =============================================================================
 * AUTOTILING
 * =============================================================================
 * Autotiling wählt automatisch das passende Sprite basierend auf Nachbar-Tiles.
 * Dadurch entstehen schöne Übergänge zwischen verschiedenen Terrain-Typen.
 */

/** Autotile-Textur für animiertes Wasser */
static Texture2D tex_water_autotile;

/** Flag ob Autotile-Texturen geladen wurden */
static bool autotiles_loaded = false;

/**
 * Lädt die Tilesets für eine Extended Map.
 * Wird aufgerufen wenn eine .emap geladen wurde.
 *
 * @param map Zeiger auf die geladene Map
 */
static void load_extended_tilesets(Map *map)
{
    if (!map->extended || map->tileset_count == 0)
    {
        return;
    }

    /* Vorherige Extended-Texturen freigeben */
    for (int i = 0; i < extended_tileset_count; i++)
    {
        if (extended_tilesets[i].id != 0)
        {
            UnloadTexture(extended_tilesets[i]);
            extended_tilesets[i] = (Texture2D){0};
        }
    }

    extended_tileset_count = 0;
    current_extended_map = map;

    printf("Lade Extended Map Tilesets aus: %s\n", map->tileset_path);

    /* Tilesets laden */
    for (int i = 0; i < map->tileset_count && i < MAX_TILESETS; i++)
    {
        TilesetInfo *ts = &map->tilesets[i];

        /* Pfad zusammenbauen: "../" + tileset_path + "/" + image */
        char full_path[512];
        snprintf(full_path, sizeof(full_path), "../%s/%s", map->tileset_path, ts->image);

        extended_tilesets[i] = load_texture_safe(full_path);
        extended_tileset_count++;

        if (extended_tilesets[i].id != 0)
        {
            printf("  [%d] %s: %dx%d (firstgid=%d, columns=%d)\n",
                   i, ts->name, extended_tilesets[i].width, extended_tilesets[i].height,
                   ts->firstgid, ts->columns);
        }
    }

    extended_map_loaded = (extended_tileset_count > 0);
    printf("Extended Tilesets geladen: %d\n", extended_tileset_count);
}

/**
 * Findet den Tileset-Index für eine Tile-ID.
 *
 * @param tile_id Die globale Tile-ID
 * @return Index des Tilesets oder -1 wenn nicht gefunden
 */
static int find_tileset_index(int tile_id)
{
    if (tile_id == 0 || current_extended_map == NULL)
    {
        return -1;
    }

    /* Rückwärts durchgehen (größte firstgid zuerst) */
    for (int i = current_extended_map->tileset_count - 1; i >= 0; i--)
    {
        if (tile_id >= current_extended_map->tilesets[i].firstgid)
        {
            return i;
        }
    }

    return -1;
}

/**
 * Zeichnet ein einzelnes Tile aus einer Extended Map.
 *
 * @param tile_id Die globale Tile-ID (0 = transparent)
 * @param px Pixel-X-Position
 * @param py Pixel-Y-Position
 */
static void draw_extended_tile(int tile_id, int px, int py)
{
    if (tile_id == 0)
    {
        return;  /* Transparent */
    }

    int ts_idx = find_tileset_index(tile_id);
    if (ts_idx < 0 || extended_tilesets[ts_idx].id == 0)
    {
        return;  /* Tileset nicht geladen */
    }

    TilesetInfo *ts = &current_extended_map->tilesets[ts_idx];
    int local_id = tile_id - ts->firstgid;

    /* Sprite-Position im Tileset berechnen (32x32 Tiles in Tileset) */
    int src_x = (local_id % ts->columns) * TILESET_TILE_SIZE;
    int src_y = (local_id / ts->columns) * TILESET_TILE_SIZE;

    /* Source: 32x32 aus Tileset, Dest: TILE_SIZE (48x48) auf Bildschirm */
    Rectangle src = { src_x, src_y, TILESET_TILE_SIZE, TILESET_TILE_SIZE };
    Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };

    DrawTexturePro(extended_tilesets[ts_idx], src, dest, (Vector2){0, 0}, 0, WHITE);
}

/**
 * Gehört ein Layer "nach oben", also ÜBER die Figuren?
 *
 * Baumkronen und Dächer sollen den Spieler verdecken, wenn er dahinter
 * läuft. In der Map heißen diese Layer "tree" und "..._up"
 * (building_up, farm_up). strstr() sucht einen Teilstring.
 */
static bool is_upper_layer(const char *name)
{
    return strcmp(name, "tree") == 0 || strstr(name, "_up") != NULL;
}

/**
 * Rendert die Layer einer Extended Map.
 *
 * Wird pro Frame ZWEIMAL aufgerufen:
 *   1. upper = false: Boden, Wasser, Wände ...   (unter den Figuren)
 *   2. Figuren zeichnen
 *   3. upper = true:  Baumkronen, Dächer         (über den Figuren)
 *
 * So entsteht der Eindruck von Tiefe, obwohl alles flach gezeichnet wird.
 *
 * @param map Die Extended Map
 * @param cam_x Kamera X-Offset
 * @param cam_y Kamera Y-Offset
 * @param upper true = nur obere Layer zeichnen, false = nur untere
 */
static void render_extended_layers(Map *map, int cam_x, int cam_y, bool upper)
{
    for (int layer = 0; layer < map->layer_count; layer++)
    {
        MapLayer *ml = &map->layers[layer];
        if (ml->tiles == NULL)
        {
            continue;
        }

        /* Nur die Layer der gewünschten Ebene zeichnen */
        if (is_upper_layer(ml->name) != upper)
        {
            continue;
        }

        for (int y = 0; y < SCREEN_TILES_Y; y++)
        {
            for (int x = 0; x < SCREEN_TILES_X; x++)
            {
                int world_x = cam_x + x;
                int world_y = cam_y + y;

                /* Bounds-Check */
                if (world_x < 0 || world_x >= map->width ||
                    world_y < 0 || world_y >= map->height)
                {
                    continue;
                }

                int tile_id = ml->tiles[world_y * map->width + world_x];
                if (tile_id != 0)
                {
                    int px = x * TILE_SIZE;
                    int py = y * TILE_SIZE;
                    draw_extended_tile(tile_id, px, py);
                }
            }
        }
    }
}

/**
 * Gibt Extended Map Texturen frei.
 */
static void unload_extended_tilesets(void)
{
    for (int i = 0; i < extended_tileset_count; i++)
    {
        if (extended_tilesets[i].id != 0)
        {
            UnloadTexture(extended_tilesets[i]);
            extended_tilesets[i] = (Texture2D){0};
        }
    }
    extended_tileset_count = 0;
    extended_map_loaded = false;
    current_extended_map = NULL;
}

/*
 * =============================================================================
 * TEXT-RENDERING
 * =============================================================================
 */

/**
 * Zeichnet Text mit dem Pixel-Font.
 * Verwendet DrawTextEx für bessere Kontrolle über Spacing.
 *
 * @param text Der Text
 * @param x X-Position
 * @param y Y-Position
 * @param size Schriftgröße
 * @param color Textfarbe
 */
static void draw_text(const char *text, int x, int y, int size, Color color)
{
    if (font_loaded && game_font.glyphCount > 0)
    {
        /* DrawTextEx mit dem Monogram Pixel-Font */
        /* Spacing proportional zur Größe für gute Lesbarkeit */
        float spacing = (float)size / 10.0f;
        DrawTextEx(game_font, text, (Vector2){(float)x, (float)y}, (float)size, spacing, color);
    }
    else
    {
        /* Fallback auf Default-Font */
        DrawText(text, x, y, size, color);
    }
}

/*
 * =============================================================================
 * FALLBACK-RENDERING
 * =============================================================================
 * Falls keine Sprites vorhanden sind, werden einfache Formen gezeichnet.
 */

/**
 * Zeichnet ein farbiges Rechteck als Fallback für fehlende Sprites.
 *
 * @param x X-Position in Pixeln
 * @param y Y-Position in Pixeln
 * @param color Die Farbe
 */
static void draw_fallback_tile(int x, int y, Color color)
{
    DrawRectangle(x, y, TILE_SIZE, TILE_SIZE, color);

    /* Rand für bessere Sichtbarkeit */
    DrawRectangleLines(x, y, TILE_SIZE, TILE_SIZE,
                       (Color){color.r / 2, color.g / 2, color.b / 2, 255});
}

/**
 * Zeichnet den Spieler als Fallback (ohne Sprite).
 *
 * Der Spieler wird als gelbes Dreieck gezeichnet, das
 * in die Blickrichtung zeigt.
 *
 * @param x X-Position in Pixeln
 * @param y Y-Position in Pixeln
 * @param facing Blickrichtung
 * @param has_sword Hat der Spieler ein Schwert?
 */
static void draw_fallback_player(int x, int y, Direction facing, bool has_sword)
{
    Color color = has_sword ? (Color){0, 200, 200, 255} : YELLOW;

    /* Mittelpunkt des Tiles */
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

/*
 * =============================================================================
 * SPRITE-LADEN
 * =============================================================================
 */

/**
 * Lädt eine Textur und gibt eine Warnung aus falls nicht gefunden.
 *
 * @param path Vollständiger Pfad zur Datei
 * @return Die geladene Textur (oder leere Textur bei Fehler)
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

/**
 * Berechnet die Source-Rectangle für ein Sprite aus einem Character-Spritesheet.
 *
 * Pipoya Character Sprites Layout (96x128 für 32x32 Sprites):
 * - 3 Spalten (Animationsframes)
 * - 4 Zeilen (Richtungen: down, left, right, up)
 *
 * @param direction Blickrichtung (DIR_UP, DIR_DOWN, etc.)
 * @param frame Animationsframe (0-2)
 * @return Rectangle für DrawTexturePro
 */
static Rectangle get_char_sprite_rect(Direction direction, int frame)
{
    /* Mapping von Direction zu Zeile im Spritesheet */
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

/**
 * Lädt alle benötigten Sprites aus dem gfx/ Verzeichnis.
 */
static void load_all_sprites(void)
{
    printf("Lade Sprites aus gfx/...\n");

    /* Base Tileset laden */
    tex_tileset = load_texture_safe(TILESET_PATH "[Base]BaseChip_pipo.png");

    /* Separate Tile-Texturen für bessere Kachelung */
    tex_grass = load_texture_safe(TILESET_PATH "[A]_type1/[A]Grass1_pipo.png");
    tex_water = load_texture_safe(TILESET_PATH "[A]_type1/[A]Water1_pipo.png");
    tex_dirt = load_texture_safe(TILESET_PATH "[A]_type1/[A]Dirt1_pipo.png");
    tex_flower = load_texture_safe(TILESET_PATH "[A]_type1/[A]Flower_pipo.png");

    /* Tile-Rechtecke im Tileset definieren (32x32 Tiles) */
    /* BaseChip_pipo.png ist 256x4256 (8x133 Tiles bei 32x32) */

    /* Gras - aus separater Textur, erstes 32x32 Tile */
    tile_rects[TILE_GRASS] = (Rectangle){ 0, 0, 32, 32 };

    /* Wand (graues Stein-Tile aus dem Boden-Bereich) */
    tile_rects[TILE_WALL] = (Rectangle){ 0, 576, 32, 32 };

    /* Baum - runder grüner Baum aus BaseChip (Zeile 0, Spalte 0-1 ist 64x64) */
    /* Einzelner 32x32 Baum bei Spalte 2 */
    tile_rects[TILE_TREE] = (Rectangle){ 64, 0, 32, 32 };

    /* Wasser - aus separater Textur, mittleres einfarbiges Tile */
    tile_rects[TILE_WATER] = (Rectangle){ 0, 96, 32, 32 };

    /* Spieler-Spritesheet (Katzen-Character) */
    tex_player_sheet = load_texture_safe(CHAR_PATH "pipo-nekonin001.png");

    /* NPCs (verschiedene Charaktere für Quest-NPCs) */
    /* npc1 = Alter Mann (weißer Charakter) */
    tex_npc[0] = load_texture_safe(CHAR_PATH "pipo-nekonin016.png");
    /* npc2 = Händlerin (roter Charakter) */
    tex_npc[1] = load_texture_safe(CHAR_PATH "pipo-nekonin007.png");
    /* npc3 = Gelehrter (blauer Charakter) */
    tex_npc[2] = load_texture_safe(CHAR_PATH "pipo-nekonin009.png");
    /* npc4 = Weise Frau (grüner Charakter) */
    tex_npc[3] = load_texture_safe(CHAR_PATH "pipo-nekonin005.png");
    /* Reserve (gelber Charakter) */
    tex_npc[4] = load_texture_safe(CHAR_PATH "pipo-nekonin003.png");

    /* Gegner: je Art ein eigenes Spritesheet */
    tex_enemy = load_texture_safe(CHAR_PATH "pipo-nekonin015.png");          /* Spinnen-Dämon */
    tex_enemy_bat = load_texture_safe(CHAR_PATH "pipo-nekonin020.png");      /* Fledermaus */
    tex_enemy_pumpkin = load_texture_safe(CHAR_PATH "pipo-nekonin021.png");  /* Kürbis */

    /* Hearts für Leben */
    tex_hearts = load_texture_safe(HEALTH_PATH "hearts.png");

    textures_loaded = true;
    printf("Sprites geladen.\n");

    /* Wasser-Autotile für Animation laden */
    tex_water_autotile = load_texture_safe(TILESET_PATH "[A]_type1/[A]Water1_pipo.png");
    if (tex_water_autotile.id != 0)
    {
        autotiles_loaded = true;
    }

    /* Monogram TTF-Font laden */
    if (FileExists(FONT_PATH))
    {
        /* TTF Font laden mit einer vernünftigen Größe */
        game_font = LoadFontEx(FONT_PATH, FONT_SIZE, NULL, 0);

        /* WICHTIG: Nearest-Neighbor Filter für scharfe Pixel-Art */
        SetTextureFilter(game_font.texture, TEXTURE_FILTER_POINT);

        font_loaded = true;
        printf("Monogram-Font geladen: %s (baseSize=%d, glyphCount=%d)\n",
               FONT_PATH, game_font.baseSize, game_font.glyphCount);
    }
    else
    {
        /* Fallback auf Default-Font */
        game_font = GetFontDefault();
        SetTextureFilter(game_font.texture, TEXTURE_FILTER_POINT);
        font_loaded = true;
        printf("Hinweis: Monogram-Font nicht gefunden, nutze Default-Font\n");
    }
}

/**
 * Gibt alle geladenen Texturen frei.
 */
static void unload_all_sprites(void)
{
    if (!textures_loaded) return;

    if (tex_tileset.id != 0) UnloadTexture(tex_tileset);
    if (tex_grass.id != 0) UnloadTexture(tex_grass);
    if (tex_water.id != 0) UnloadTexture(tex_water);
    if (tex_dirt.id != 0) UnloadTexture(tex_dirt);
    if (tex_flower.id != 0) UnloadTexture(tex_flower);
    if (tex_player_sheet.id != 0) UnloadTexture(tex_player_sheet);

    for (int i = 0; i < 5; i++)
    {
        if (tex_npc[i].id != 0) UnloadTexture(tex_npc[i]);
    }

    if (tex_enemy.id != 0) UnloadTexture(tex_enemy);
    if (tex_enemy_bat.id != 0) UnloadTexture(tex_enemy_bat);
    if (tex_enemy_pumpkin.id != 0) UnloadTexture(tex_enemy_pumpkin);
    if (tex_hearts.id != 0) UnloadTexture(tex_hearts);

    /* Wasser-Autotile freigeben */
    if (tex_water_autotile.id != 0) UnloadTexture(tex_water_autotile);
    autotiles_loaded = false;

    /* Extended Map Tilesets freigeben */
    unload_extended_tilesets();

    /* Font freigeben */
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

/**
 * Zeichnet ein Tile an der angegebenen Bildschirmposition.
 *
 * @param tile Der Tile-Typ
 * @param screen_x Bildschirm-X (in Tiles)
 * @param screen_y Bildschirm-Y (in Tiles)
 */
static void draw_tile(TileType tile, int screen_x, int screen_y)
{
    int px = screen_x * TILE_SIZE;
    int py = screen_y * TILE_SIZE;
    Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };

    /* Gras-Hintergrund Rectangle (wiederverwendet) */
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
            /* Gras-Hintergrund + grüner Busch */
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){64, 0, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){0, 100, 0, 255});
            return;

        case TILE_PATH:
            /* Erdweg/Pfad */
            if (tex_dirt.id != 0)
                DrawTexturePro(tex_dirt, (Rectangle){0, 128, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){139, 119, 101, 255});
            return;

        case TILE_FLOWER:
            /* Blumenwiese (Gras + Blumen) */
            if (tex_flower.id != 0)
                DrawTexturePro(tex_flower, (Rectangle){0, 128, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){255, 182, 193, 255});
            return;

        case TILE_BUSH:
            /* Kleiner Busch auf Gras */
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){0, 0, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){0, 128, 0, 255});
            return;

        case TILE_ROCK:
            /* Felsen auf Gras */
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){128, 0, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){128, 128, 128, 255});
            return;

        case TILE_BRIDGE:
            /* Holzbrücke */
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){64, 96, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){139, 90, 43, 255});
            return;

        case TILE_SAND:
            /* Sand */
            if (tex_dirt.id != 0)
                DrawTexturePro(tex_dirt, (Rectangle){0, 128, 32, 32}, dest, (Vector2){0, 0}, 0, (Color){255, 220, 180, 255});
            else
                draw_fallback_tile(px, py, (Color){238, 214, 175, 255});
            return;

        case TILE_HOUSE_WALL:
            /* Hauswand */
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){0, 640, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){160, 82, 45, 255});
            return;

        case TILE_DOOR:
            /* Tür */
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){128, 160, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){101, 67, 33, 255});
            return;

        case TILE_FENCE:
            /* Holzzaun auf Gras */
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){64, 64, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){139, 90, 43, 255});
            return;

        default:
            draw_fallback_tile(px, py, MAGENTA);
            return;
    }
}

/*
 * =============================================================================
 * AUTOTILE-RENDERING
 * =============================================================================
 */

/**
 * Zeichnet ein Tile mit Autotiling.
 * Prüft Nachbarn und wählt das passende Sprite.
 *
 * @param map Die Map
 * @param world_x Welt-X-Koordinate
 * @param world_y Welt-Y-Koordinate
 * @param screen_x Bildschirm-X (in Tiles)
 * @param screen_y Bildschirm-Y (in Tiles)
 */
static void draw_tile_autotile(Map *map, int world_x, int world_y, int screen_x, int screen_y)
{
    TileType tile = map_get_tile(map, world_x, world_y);

    int px = screen_x * TILE_SIZE;
    int py = screen_y * TILE_SIZE;
    Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };

    /* Wasser - animiertes Wasser aus Zeile 4 des Autotile-Tilesets */
    if (tile == TILE_WATER && autotiles_loaded && tex_water_autotile.id != 0)
    {
        /* Zeile 4 (y=128) hat einfarbiges Wasser, Spalten 0-2 sind Animation-Frames */
        Rectangle src = { (anim_frame % 3) * 32, 4 * 32, 32, 32 };
        DrawTexturePro(tex_water_autotile, src, dest, (Vector2){0, 0}, 0, WHITE);
        return;
    }

    /* Für alle anderen Tiles: Standard-Rendering */
    draw_tile(tile, screen_x, screen_y);
}

/**
 * Zeichnet den Spieler an der angegebenen Position.
 *
 * @param player Zeiger auf den Spieler
 * @param screen_x Bildschirm-X (in Tiles)
 * @param screen_y Bildschirm-Y (in Tiles)
 */
static void draw_player(Player *player, int screen_x, int screen_y)
{
    int px = screen_x * TILE_SIZE;
    int py = screen_y * TILE_SIZE;

    if (!player->alive && tex_player_sheet.id != 0)
    {
        /*
         * Toter Spieler: dasselbe Sprite, aber grau und um 90 Grad gekippt.
         * DrawTexturePro dreht um den Punkt "origin". Damit die Figur um
         * ihre Mitte kippt, liegt origin in der Mitte und dest wird um
         * eine halbe Kachel verschoben.
         */
        Rectangle src = get_char_sprite_rect(DIR_DOWN, 1);
        Rectangle dest = { px + TILE_SIZE / 2, py + TILE_SIZE / 2, TILE_SIZE, TILE_SIZE };
        Vector2 origin = { TILE_SIZE / 2, TILE_SIZE / 2 };
        DrawTexturePro(tex_player_sheet, src, dest, origin, 90, GRAY);
        return;
    }

    if (tex_player_sheet.id != 0)
    {
        /* Animation nur wenn Spieler sich bewegt, sonst Idle (Frame 1 = Mitte) */
        int frame = player_is_moving ? anim_frame : 1;
        Rectangle src = get_char_sprite_rect(player->facing, frame);
        Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };
        DrawTexturePro(tex_player_sheet, src, dest, (Vector2){0, 0}, 0, WHITE);
    }
    else
    {
        draw_fallback_player(px, py, player->facing, player->has_sword);
    }
}

/**
 * Zeichnet eine Entity an der angegebenen Position.
 *
 * @param entity Zeiger auf die Entity
 * @param screen_x Bildschirm-X (in Tiles)
 * @param screen_y Bildschirm-Y (in Tiles)
 */
static void draw_entity(Entity *entity, int screen_x, int screen_y)
{
    int px = screen_x * TILE_SIZE;
    int py = screen_y * TILE_SIZE;
    Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };

    Texture2D *sheet = NULL;
    const Rectangle *item_rect = NULL;
    Color fallback_color = MAGENTA;

    switch (entity->type)
    {
        case ENTITY_NPC:
            /* Verschiedene NPCs basierend auf Sprite-Name (npc1, npc2, npc3, npc4) */
            {
                int npc_idx = 0;  /* Default: erster NPC */
                if (strstr(entity->sprite, "npc1") != NULL) npc_idx = 0;
                else if (strstr(entity->sprite, "npc2") != NULL) npc_idx = 1;
                else if (strstr(entity->sprite, "npc3") != NULL) npc_idx = 2;
                else if (strstr(entity->sprite, "npc4") != NULL) npc_idx = 3;
                else npc_idx = 4;  /* Reserve für andere NPCs */

                if (tex_npc[npc_idx].id != 0)
                {
                    sheet = &tex_npc[npc_idx];
                }
            }
            fallback_color = BLUE;
            break;

        case ENTITY_ENEMY:
            /* Gegner-Art am Sprite-Namen erkennen (aus entities.txt) */
            if (strstr(entity->sprite, "bat") != NULL)
                sheet = &tex_enemy_bat;
            else if (strstr(entity->sprite, "pumpkin") != NULL)
                sheet = &tex_enemy_pumpkin;
            else
                sheet = &tex_enemy;
            fallback_color = RED;
            break;

        case ENTITY_ITEM:
            /* Items: Icon aus dem Base-Tileset (falls bekannt) */
            if (strstr(entity->sprite, "sword") != NULL)
            {
                item_rect = &ICON_SWORD;
                fallback_color = GOLD;
            }
            else if (strstr(entity->sprite, "chest") != NULL)
            {
                fallback_color = (Color){139, 90, 43, 255};  /* Braune Truhe */
            }
            else
            {
                fallback_color = YELLOW;
            }
            /* item_rect bleibt NULL -> Fallback wird genutzt */
            break;
    }

    if (sheet != NULL && sheet->id != 0)
    {
        /* NPCs: Idle-Frame (Mitte = 1), Enemies: animiert */
        int frame = (entity->type == ENTITY_NPC) ? 1 : anim_frame;
        Rectangle src = get_char_sprite_rect(DIR_DOWN, frame);
        DrawTexturePro(*sheet, src, dest, (Vector2){0, 0}, 0, WHITE);
    }
    else if (item_rect != NULL && tex_tileset.id != 0)
    {
        /*
         * Item aus Tileset, das sanft auf und ab schwebt.
         *
         * sinf() pendelt zwischen -1 und +1. GetTime() sind die Sekunden
         * seit Programmstart. Mal 4 Pixel ergibt ein Schweben von +-4 Pixeln.
         */
        float bob = sinf((float)GetTime() * 3.0f) * 4.0f;

        /* Schatten am Boden (wird kleiner, wenn das Item höher schwebt) */
        DrawEllipse(px + TILE_SIZE / 2, py + TILE_SIZE - 6,
                    12 + bob / 2, 4, (Color){0, 0, 0, 90});

        dest.y += bob - 4;
        DrawTexturePro(tex_tileset, *item_rect, dest, (Vector2){0, 0}, 0, WHITE);
    }
    else
    {
        draw_fallback_tile(px, py, fallback_color);

        /* Symbol für Entity-Typ */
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

/**
 * Zeichnet alle Partikel aus der Liste.
 *
 * Ein ganz normaler Listendurchlauf (wie beim Zeichnen der Entities):
 * Nur LESEN, nichts löschen. Gelöscht wird in particles_update().
 *
 * Partikel-Positionen sind in Tiles (float). Umrechnung in Pixel:
 *   pixel = (tile - kamera) * TILE_SIZE
 *
 * Gegen Ende ihrer Lebenszeit werden Partikel durchsichtig:
 *   alpha = 255 * life / max_life   (255 = voll sichtbar, 0 = unsichtbar)
 */
static void draw_particles(Node *particles, int cam_x, int cam_y)
{
    Node *curr = particles;
    while (curr != NULL)
    {
        Particle *p = (Particle *)curr->data;

        float px = (p->x - cam_x) * TILE_SIZE;
        float py = (p->y - cam_y) * TILE_SIZE;
        unsigned char alpha = (unsigned char)(255 * p->life / p->max_life);

        DrawRectangle((int)(px - p->size / 2), (int)(py - p->size / 2),
                      (int)p->size, (int)p->size,
                      (Color){p->r, p->g, p->b, alpha});

        curr = curr->next;
    }
}

/**
 * Zeichnet Text horizontal zentriert.
 *
 * MeasureTextEx() berechnet, wie breit der Text in Pixeln wird.
 * Dann ist der linke Rand: (Fensterbreite - Textbreite) / 2
 */
static void draw_text_centered(const char *text, int y, int size, Color color)
{
    float spacing = (float)size / 10.0f;
    Vector2 text_size = MeasureTextEx(game_font, text, (float)size, spacing);
    draw_text(text, (WINDOW_WIDTH - (int)text_size.x) / 2, y, size, color);
}

/**
 * Liefert das Icon (Ausschnitt im Tileset) zu einem Inventar-Item.
 *
 * @return Pointer auf das Rechteck, oder NULL wenn es kein Icon gibt
 */
static const Rectangle *icon_for_item(const char *item_name)
{
    if (strcmp(item_name, "Schluessel") == 0) return &ICON_KEY;
    if (strcmp(item_name, "Amulett") == 0)    return &ICON_AMULET;
    return NULL;
}

/** Zeichnet ein 32x32-Icon aus dem Tileset vergrößert auf 40x40 */
static void draw_icon(const Rectangle *icon, int x, int y)
{
    DrawTexturePro(tex_tileset, *icon, (Rectangle){x, y, 40, 40}, (Vector2){0, 0}, 0, WHITE);
}

/*
 * =============================================================================
 * RENDER-INTERFACE IMPLEMENTATION
 * =============================================================================
 */

/**
 * Initialisiert das raylib-Rendering.
 *
 * Öffnet ein Fenster und lädt alle Sprites.
 */
void render_init(void)
{
    /* Fenster konfigurieren - mit Resize-Möglichkeit */
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);

    /* Fenster öffnen */
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Retro RPG - Full Fancy Version");

    /* RenderTexture für Skalierung erstellen */
    render_target = LoadRenderTexture(WINDOW_WIDTH, WINDOW_HEIGHT);
    SetTextureFilter(render_target.texture, TEXTURE_FILTER_POINT);  /* Pixel-Art scharf halten */

    /* Frame-Rate setzen */
    SetTargetFPS(60);

    /* Sprites laden */
    load_all_sprites();

#ifdef USE_RAYLIB_AUDIO
    /* Audio initialisieren und Musik starten */
    audio_init();
    audio_play_music("overworld");
#endif

    printf("raylib initialisiert: %dx%d Fenster\n", WINDOW_WIDTH, WINDOW_HEIGHT);
    printf("Druecke F fuer Vollbild-Modus, M fuer Musik an/aus\n");
}

/**
 * Rendert einen kompletten Frame.
 *
 * Reihenfolge:
 * 1. BeginDrawing()
 * 2. Hintergrund löschen
 * 3. Map-Tiles
 * 4. Entities
 * 5. Spieler
 * 6. UI/Status
 * 7. Dialog-Box (über allem)
 * 8. EndDrawing()
 */
void render_frame(Game *game)
{
#ifdef USE_RAYLIB_AUDIO
    /* Audio-Stream updaten (für Musik) */
    audio_update();
#endif

    /* Animation-Timer updaten */
    anim_counter++;
    if (anim_counter >= 15)  /* Alle 15 Frames (~4 FPS bei 60 FPS) */
    {
        anim_counter = 0;
        anim_frame = (anim_frame + 1) % CHAR_FRAMES_PER_DIR;
    }

    /* Skalierung für Fenster/Vollbild berechnen */
    int screen_w = GetScreenWidth();
    int screen_h = GetScreenHeight();
    float scale_x = (float)screen_w / WINDOW_WIDTH;
    float scale_y = (float)screen_h / WINDOW_HEIGHT;
    float scale = (scale_x < scale_y) ? scale_x : scale_y;  /* Aspect Ratio beibehalten */
    int offset_x = (screen_w - (int)(WINDOW_WIDTH * scale)) / 2;
    int offset_y = (screen_h - (int)(WINDOW_HEIGHT * scale)) / 2;

    /* In RenderTexture zeichnen (fixe Auflösung) */
    BeginTextureMode(render_target);

    /* Hintergrund */
    ClearBackground(BLACK);

    /* 1. Map rendern */
    /* Extended Map: Tilesets laden falls noch nicht geschehen */
    if (game->map.extended && !extended_map_loaded)
    {
        load_extended_tilesets(&game->map);
    }

    /* Extended Map: Multi-Layer Rendering */
    if (game->map.extended && extended_map_loaded)
    {
        render_extended_layers(&game->map, game->camera.x, game->camera.y, false);
    }
    else
    {
        /* Standard-Rendering mit Autotiling */
        for (int y = 0; y < SCREEN_TILES_Y; y++)
        {
            for (int x = 0; x < SCREEN_TILES_X; x++)
            {
                int world_x = game->camera.x + x;
                int world_y = game->camera.y + y;
                draw_tile_autotile(&game->map, world_x, world_y, x, y);
            }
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

    /* 3a. Obere Map-Layer (Baumkronen, Dächer) ÜBER den Figuren */
    if (game->map.extended && extended_map_loaded)
    {
        render_extended_layers(&game->map, game->camera.x, game->camera.y, true);
    }

    /* 3b. Partikel (über allem in der Welt, unter dem HUD) */
    draw_particles(game->particles, game->camera.x, game->camera.y);

    /* 3c. Debug-Overlay für Collision (Toggle mit C-Taste) */
    if (debug_collision)
    {
        for (int y = 0; y < SCREEN_TILES_Y; y++)
        {
            for (int x = 0; x < SCREEN_TILES_X; x++)
            {
                int world_x = game->camera.x + x;
                int world_y = game->camera.y + y;
                int px = x * TILE_SIZE;
                int py = y * TILE_SIZE;

                if (map_is_solid(&game->map, world_x, world_y))
                {
                    /* Rotes halbtransparentes Overlay für solid Tiles */
                    DrawRectangle(px, py, TILE_SIZE, TILE_SIZE, (Color){255, 0, 0, 100});
                    DrawRectangleLines(px, py, TILE_SIZE, TILE_SIZE, (Color){255, 0, 0, 200});
                }

                /* Koordinaten anzeigen (kleine Schrift) */
                char coords[16];
                snprintf(coords, sizeof(coords), "%d,%d", world_x, world_y);
                DrawText(coords, px + 2, py + 2, 10, (Color){255, 255, 255, 150});
            }
        }

        /* Spieler-Position prominent anzeigen */
        char player_pos[32];
        snprintf(player_pos, sizeof(player_pos), "Player: %d, %d", game->player.x, game->player.y);
        DrawRectangle(5, 30, 180, 25, (Color){0, 0, 0, 200});
        DrawText(player_pos, 10, 35, 20, YELLOW);
    }

    /* 3d. SPACE-Hinweis über NPC anzeigen, wenn Spieler daneben steht */
    if (!dialog_is_active())
    {
        /* Position vor dem Spieler berechnen */
        int target_x = game->player.x;
        int target_y = game->player.y;
        switch (game->player.facing)
        {
            case DIR_UP:    target_y--; break;
            case DIR_DOWN:  target_y++; break;
            case DIR_LEFT:  target_x--; break;
            case DIR_RIGHT: target_x++; break;
        }

        /* NPC an dieser Position suchen */
        Node *npc_check = game->entities;
        while (npc_check != NULL)
        {
            Entity *e = (Entity *)npc_check->data;
            if (e->type == ENTITY_NPC && e->x == target_x && e->y == target_y)
            {
                /* NPC gefunden - Hinweis über dem NPC anzeigen */
                int npc_screen_x = e->x - game->camera.x;
                int npc_screen_y = e->y - game->camera.y;
                int px = npc_screen_x * TILE_SIZE + TILE_SIZE / 2;
                int py = npc_screen_y * TILE_SIZE - 10;

                /* Hintergrund für bessere Lesbarkeit */
                DrawRectangle(px - 45, py - 5, 90, 28, (Color){0, 0, 0, 180});
                draw_text("SPACE", px - 38, py, 24, (Color){255, 255, 100, 255});
                break;
            }
            npc_check = npc_check->next;
        }
    }

    /* 4. UI/Status */
    /* Victory-Flag aus dialog.h */
    extern bool game_victory;

    if (game_victory)
    {
        /* Victory Screen - abgedunkelter Hintergrund, Konfetti kommt aus der Partikel-Liste */
        DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, (Color){0, 0, 0, 120});

        /* Goldener Banner */
        DrawRectangle(0, WINDOW_HEIGHT/2 - 100, WINDOW_WIDTH, 200, (Color){50, 40, 20, 240});
        DrawRectangle(0, WINDOW_HEIGHT/2 - 98, WINDOW_WIDTH, 2, (Color){255, 215, 0, 255});
        DrawRectangle(0, WINDOW_HEIGHT/2 + 96, WINDOW_WIDTH, 2, (Color){255, 215, 0, 255});

        /* Text */
        draw_text_centered("QUEST ERFUELLT!", WINDOW_HEIGHT/2 - 80, 48, (Color){255, 215, 0, 255});
        draw_text_centered("Du hast den alten Wald von", WINDOW_HEIGHT/2 - 20, 28, WHITE);
        draw_text_centered("seinem Fluch befreit!", WINDOW_HEIGHT/2 + 15, 28, WHITE);
        draw_text_centered("Druecke R fuer neues Spiel", WINDOW_HEIGHT/2 + 60, 24, (Color){180, 180, 180, 255});

        /* Konfetti über dem Banner noch einmal zeichnen, damit es davor fällt */
        draw_particles(game->particles, game->camera.x, game->camera.y);
    }
    else if (!game->player.alive)
    {
        /* Game Over Overlay - unterhalb der Mitte, damit man den
         * umgefallenen Spieler (in der Bildmitte) noch sieht */
        int banner_y = WINDOW_HEIGHT - 240;
        DrawRectangle(0, banner_y, WINDOW_WIDTH, 120, (Color){0, 0, 0, 200});
        draw_text_centered("GAME OVER", banner_y + 15, 48, RED);
        draw_text_centered("Druecke R zum Neustarten", banner_y + 70, 28, WHITE);
    }
    else
    {
        /* Status-Bar unten (halbtransparenter Hintergrund) */
        DrawRectangle(0, WINDOW_HEIGHT - 55, WINDOW_WIDTH, 55, (Color){0, 0, 0, 150});

        int x_offset = 20;
        int icon_y = WINDOW_HEIGHT - 48;

        /* Schwert als Icon */
        if (game->player.has_sword)
        {
            draw_icon(&ICON_SWORD, x_offset, icon_y);
            x_offset += 50;
        }

        /*
         * Inventar: Liste durchlaufen, für jedes Item ein Icon zeichnen.
         * Items ohne Icon werden als Text angezeigt.
         */
        Node *inv = game->player.inventory;
        while (inv != NULL)
        {
            /* Item-Name aus der LinkedList holen */
            typedef struct { char name[32]; } InvItem;
            InvItem *item = (InvItem *)inv->data;

            const Rectangle *icon = icon_for_item(item->name);
            if (icon != NULL)
            {
                draw_icon(icon, x_offset, icon_y);
                x_offset += 50;
            }
            else
            {
                draw_text(item->name, x_offset, WINDOW_HEIGHT - 42, 32, (Color){220, 220, 220, 255});
                x_offset += (int)MeasureTextEx(game_font, item->name, 32, 3.2f).x + 20;
            }

            inv = inv->next;
        }

        /* Siege-Zähler rechtsbündig: Totenkopf + Zahl */
        char kills_text[16];
        snprintf(kills_text, sizeof(kills_text), "x %d", game->player.kills);
        int text_w = (int)MeasureTextEx(game_font, kills_text, 32, 3.2f).x;
        int kills_x = WINDOW_WIDTH - 20 - text_w;
        draw_text(kills_text, kills_x, WINDOW_HEIGHT - 42, 32, (Color){255, 120, 120, 255});
        draw_icon(&ICON_SKULL, kills_x - 48, icon_y);
    }

    /* 5. Dialog-Box (über allem) */
    if (dialog_is_active())
    {
        /* Halbtransparenter Hintergrund oben mit mehr Padding */
        DrawRectangle(30, 30, WINDOW_WIDTH - 60, 230, (Color){0, 0, 0, 230});
        DrawRectangleLines(30, 30, WINDOW_WIDTH - 60, 230, WHITE);

        /* Sprecher-Name */
        draw_text(current_dialog.speaker, 50, 50, 36, (Color){255, 220, 100, 255});

        /* Dialog-Text (mit Zeilenumbruch bei langen Texten) */
        const char *text = current_dialog.text;
        int y = 100;

        /* Einfache Textausgabe (raylib macht automatisch kein Wrapping) */
        /* Wir teilen den Text manuell bei ca. 45 Zeichen */
        char line[55];
        int line_start = 0;
        int len = strlen(text);

        while (line_start < len && y < 245)
        {
            int line_len = 45;
            if (line_start + line_len > len) line_len = len - line_start;

            /* Wortgrenze suchen */
            while (line_len > 0 && line_start + line_len < len && text[line_start + line_len] != ' ')
            {
                line_len--;
            }
            if (line_len == 0) line_len = 45;  /* Fallback wenn kein Leerzeichen */

            strncpy(line, text + line_start, line_len);
            line[line_len] = '\0';

            draw_text(line, 50, y, 32, WHITE);
            y += 38;
            line_start += line_len;
            if (text[line_start] == ' ') line_start++;  /* Leerzeichen überspringen */
        }
    }

    EndTextureMode();

    /* RenderTexture auf Bildschirm skaliert zeichnen */
    BeginDrawing();
    ClearBackground(BLACK);

    /* Texture muss vertikal gespiegelt werden (OpenGL Koordinaten) */
    Rectangle src = { 0, 0, WINDOW_WIDTH, -WINDOW_HEIGHT };
    Rectangle dest = { offset_x, offset_y, WINDOW_WIDTH * scale, WINDOW_HEIGHT * scale };
    DrawTexturePro(render_target.texture, src, dest, (Vector2){0, 0}, 0, WHITE);

    /* FPS nur im Debug-Modus (C-Taste), damit sie im Video nicht stören */
    if (debug_collision)
    {
        DrawFPS(10, 10);
    }

    EndDrawing();
}

/**
 * Räumt das raylib-Rendering auf.
 *
 * Gibt Texturen frei und schließt das Fenster.
 */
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

/** Bewegungs-Cooldown Counter */
static int move_cooldown = 0;
#define MOVE_DELAY 8  /* Frames zwischen Bewegungen (bei 60 FPS = ~7.5 Bewegungen/Sek) */

/**
 * Liest Eingaben von raylib.
 *
 * @return Input-Struktur mit allen gedrückten Tasten
 */
Input get_input(void)
{
    Input input = {false, false, false, false, false, false, false};

    /* Fenster geschlossen? */
    if (WindowShouldClose())
    {
        input.quit = true;
        return input;
    }

    /* Vollbild umschalten mit F-Taste */
    if (IsKeyPressed(KEY_F))
    {
        if (IsWindowFullscreen())
        {
            /* Aus Vollbild zurück */
            ToggleFullscreen();
            SetWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
        }
        else
        {
            /* In Vollbild wechseln - Monitor-Auflösung holen */
            int monitor = GetCurrentMonitor();
            SetWindowSize(GetMonitorWidth(monitor), GetMonitorHeight(monitor));
            ToggleFullscreen();
        }
    }

    /* Musik an/aus mit M-Taste */
    if (IsKeyPressed(KEY_M))
    {
        audio_set_enabled(!audio_is_enabled());
    }

    /* Debug Collision-Overlay mit C-Taste */
    if (IsKeyPressed(KEY_C))
    {
        debug_collision = !debug_collision;
        printf("Debug Collision: %s\n", debug_collision ? "AN" : "AUS");
    }

    /* Bewegungs-Cooldown aktualisieren */
    if (move_cooldown > 0)
    {
        move_cooldown--;
    }

    /* Bewegungstasten - nur wenn Cooldown abgelaufen */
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

        /* Schritt-Sound bei Bewegung */
        if (moved)
        {
#ifdef USE_RAYLIB_AUDIO
            audio_play_sfx("step");
#endif
            player_is_moving = true;
            player_idle_counter = 10;  /* 10 Frames bewegend bleiben */
        }
    }

    /* Idle-Counter runterzählen */
    if (player_idle_counter > 0)
    {
        player_idle_counter--;
    }
    else
    {
        player_is_moving = false;
    }

    /* Aktionstasten */
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER))
    {
        /* Wenn Dialog aktiv ist: schließen statt Action */
        if (dialog_is_active())
        {
            dialog_close();
        }
        else
        {
            input.action = true;
        }
    }

    /* Steuerungstasten */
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
