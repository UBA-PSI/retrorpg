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

#include <math.h>   /* Neu: Mathe-Funktionen: sinf (Sinus), roundf und floorf (runden); f = float, wie bei 3.2f */

#include <stdio.h>
#include <stdlib.h>   /* rand() für das Bildschirmwackeln */
#include <string.h>
#include "raylib.h"
#include "game.h"
#include "entity.h"
#include "list.h"
#include "dialog.h"
#include "particle.h"
#include "audio.h"

/*
 * =============================================================================
 * KONSTANTEN
 * =============================================================================
 */

/** Fensterbreite in Pixeln. Neu: Ein #define ersetzt nur Text; die Klammern sichern die Rechenreihenfolge. */
#define WINDOW_WIDTH  (SCREEN_TILES_X * TILE_SIZE)

/** Fensterhöhe in Pixeln */
#define WINDOW_HEIGHT (SCREEN_TILES_Y * TILE_SIZE)

/** Pfad zu den Sprite-Dateien */
#define GFX_PATH "../gfx/"
/* Neu: Stehen zwei Strings nebeneinander, macht der Compiler einen daraus ("../gfx/" "Pipoya ..."). */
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

/*
 * Neu: static vor einer globalen Variablen (oder Funktion) heißt: nur in dieser .c-Datei sichtbar.
 * Andere Dateien können denselben Namen benutzen, ohne dass es kracht (siehe auch map.c).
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
 * Neu: { a, b, c, d } füllt die Felder eines Structs der Reihe nach (hier x, y, width, height);
 * const heißt: Der Wert darf nach dem Anlegen nicht mehr geändert werden.
 */
static const Rectangle ICON_SWORD   = { 4 * 32, 132 * 32, 32, 32 };
static const Rectangle ICON_KEY     = { 7 * 32, 131 * 32, 32, 32 };
static const Rectangle ICON_AMULET  = { 0 * 32, 126 * 32, 32, 32 };
static const Rectangle ICON_SKULL   = { 6 * 32, 131 * 32, 32, 32 };


/** Hearts für Leben-Anzeige */
static Texture2D tex_hearts;

/** Gezeichnete Frames seit Programmstart (Zeitbasis für Animationen) */
static int frame_counter = 0;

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
 * WEICHE BEWEGUNG
 * =============================================================================
 *
 * Die Spiellogik denkt in ganzen Kacheln: Der Spieler steht auf (12, 7)
 * und springt mit einem Tastendruck auf (13, 7). Würden wir genau das
 * zeichnen, würde die Figur 48 Pixel auf einmal springen.
 *
 * Darum hat der Renderer eine eigene ZEICHEN-Position (float), die der
 * echten Position in jedem Frame ein Stück hinterherläuft:
 *
 *   gezeichnet = gezeichnet + (echt - gezeichnet) * 0.25
 *
 * Pro Frame wird also ein Viertel des Rests aufgeholt:
 *
 *   Frame:      0     1     2     3     4    ...
 *   gezeichnet: 12.0  12.25 12.44 12.58 12.68 ... -> 13.0
 *
 * WICHTIG: Die Spiellogik (game.c) merkt davon nichts. Kollisionen,
 * Kämpfe und Dialoge benutzen weiter die ganzen Zahlen x und y.
 * Weiche Bewegung ist reine Darstellung.
 */

/** Welcher Anteil des Abstands pro Frame aufgeholt wird (0.0 bis 1.0) */
#define SMOOTH_FACTOR 0.25f

/** Ab diesem Abstand (in Tiles) wird nicht geglitten, sondern gesprungen */
#define SMOOTH_MAX_DISTANCE 3.0f

/** Gezeichnete Kameraposition (linke obere Ecke, in Tiles) */
static float view_x = 0.0f;
static float view_y = 0.0f;

/** Gezeichnete Spielerposition (in Tiles) */
static float player_draw_x = 0.0f;
static float player_draw_y = 0.0f;

/** Wurden die Zeichen-Positionen schon einmal gesetzt? */
static bool smooth_initialized = false;

/**
 * Bewegt einen gezeichneten Wert ein Stück in Richtung Zielwert.
 *
 * Ist der Abstand sehr groß (Neustart, Teleport), springen wir direkt
 * zum Ziel, statt quer über die Karte zu gleiten.
 *
 * @param current aktueller gezeichneter Wert
 * @param target  echter Wert aus der Spiellogik
 * @return neuer gezeichneter Wert
 */
static float approach(float current, float target)
{
    float diff = target - current;

    if (diff > SMOOTH_MAX_DISTANCE || diff < -SMOOTH_MAX_DISTANCE)
    {
        return target;
    }
    return current + diff * SMOOTH_FACTOR;
}

/**
 * Aktualisiert alle Zeichen-Positionen (einmal pro Frame).
 *
 * Für die Entities liegt die Zeichen-Position direkt im Struct
 * (draw_x, draw_y), weil es beliebig viele davon gibt.
 */
static void update_smooth_positions(Game *game)
{
    if (!smooth_initialized)
    {
        view_x = game->camera.x;
        view_y = game->camera.y;
        player_draw_x = game->player.x;
        player_draw_y = game->player.y;
        smooth_initialized = true;
    }

    view_x = approach(view_x, game->camera.x);
    view_y = approach(view_y, game->camera.y);
    player_draw_x = approach(player_draw_x, game->player.x);
    player_draw_y = approach(player_draw_y, game->player.y);

    Node *curr = game->entities;
    while (curr != NULL)
    {
        Entity *e = (Entity *)curr->data;
        e->draw_x = approach(e->draw_x, e->x);
        e->draw_y = approach(e->draw_y, e->y);
        curr = curr->next;
    }
}

/**
 * Rechnet eine Position in Tiles (float) in Bildschirm-Pixel um.
 *
 *   pixel = (tile - kamera) * TILE_SIZE
 *
 * roundf() rundet auf ganze Pixel, sonst flimmert die Pixel-Art.
 */
/*
 * Bildschirmwackeln: Bei einem Treffer wird das ganze Bild für ein paar
 * Frames um einige Pixel zufällig verschoben. shake_timer zählt runter.
 */
static int shake_timer = 0;
static int shake_x = 0;
static int shake_y = 0;

static int to_screen_x(float tile_x)
{
    return (int)roundf((tile_x - view_x) * TILE_SIZE) + shake_x;
}

static int to_screen_y(float tile_y)
{
    return (int)roundf((tile_y - view_y) * TILE_SIZE) + shake_y;
}

/**
 * Startet das Wackeln, wenn gerade ein Gegner getroffen wurde, und
 * berechnet den Versatz für diesen Frame.
 *
 * Woher weiß der Renderer von einem Treffer? Ein Gegner, dessen
 * hit_timer gerade erst gesetzt wurde (Wert 20 bzw. 19), wurde in
 * diesem Frame getroffen. Ein besiegter Gegner ist schon aus der Liste
 * verschwunden; dafür steigt player.kills.
 */
static void update_shake(Game *game)
{
    /* Neu: static in einer Funktion: Die Variable wird nur einmal angelegt (auf 0), lebt bis zum
     * Programmende und behält ihren Wert von einem Aufruf zum nächsten. */
    static int last_kills = 0;

    for (Node *curr = game->entities; curr != NULL; curr = curr->next)
    {
        Entity *e = (Entity *)curr->data;
        if (e->hit_timer >= 19)
        {
            shake_timer = 8;
        }
    }
    if (game->player.kills > last_kills)
    {
        shake_timer = 12;
    }
    last_kills = game->player.kills;

    if (shake_timer > 0)
    {
        shake_timer--;
        shake_x = rand() % 9 - 4;   /* -4 bis +4 Pixel */
        shake_y = rand() % 9 - 4;
    }
    else
    {
        shake_x = 0;
        shake_y = 0;
    }
}

/** Ist eine Pixel-Position (zumindest teilweise) auf dem Bildschirm? */
static bool is_on_screen(int px, int py)
{
    return px > -TILE_SIZE && px < WINDOW_WIDTH &&
           py > -TILE_SIZE && py < WINDOW_HEIGHT;
}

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
            /* Struct-Literal wie bei get_char_sprite_rect (weiter unten), hier mit lauter Nullen */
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
 * Gezeichnet werden nur die Kacheln, die gerade sichtbar sind. Weil die
 * Kamera weich gleitet, kann eine Kachel halb angeschnitten sein. Deshalb
 * zeichnen wir eine Kachel mehr als SCREEN_TILES_X bzw. SCREEN_TILES_Y.
 *
 * @param map Die Extended Map
 * @param upper true = nur obere Layer zeichnen, false = nur untere
 */
static void render_extended_layers(Map *map, bool upper)
{
    /* Erste (ganz oder teilweise) sichtbare Kachel */
    int first_x = (int)floorf(view_x);
    int first_y = (int)floorf(view_y);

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

        for (int y = 0; y <= SCREEN_TILES_Y; y++)
        {
            for (int x = 0; x <= SCREEN_TILES_X; x++)
            {
                int world_x = first_x + x;
                int world_y = first_y + y;

                /* Bounds-Check */
                if (world_x < 0 || world_x >= map->width ||
                    world_y < 0 || world_y >= map->height)
                {
                    continue;
                }

                int tile_id = ml->tiles[world_y * map->width + world_x];
                if (tile_id != 0)
                {
                    draw_extended_tile(tile_id, to_screen_x(world_x), to_screen_y(world_y));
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
/* WALK-BEGIN: char-sprite-rect */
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

    /* Neu: (Rectangle){a, b, c, d} baut ein Struct direkt im Ausdruck; die Werte füllen
     * x, y, width, height der Reihe nach. So kann die Funktion es gleich zurückgeben. */
    return (Rectangle){
        frame * CHAR_SPRITE_WIDTH,
        row * CHAR_SPRITE_HEIGHT,
        CHAR_SPRITE_WIDTH,
        CHAR_SPRITE_HEIGHT
    };
}
/* WALK-END: char-sprite-rect */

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
/* WALK-BEGIN: draw-tile */
static void draw_tile(TileType tile, int screen_x, int screen_y)
{
    int px = screen_x * TILE_SIZE;
    int py = screen_y * TILE_SIZE;
    Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };  /* { x, y, w, h }: füllt das Rectangle der Reihe nach */

    /* Gras-Hintergrund (wiederverwendet). Weiter unten steht (Rectangle){224, 128, 32, 32} direkt im Aufruf */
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
            /* Gras-Hintergrund + Herbstbusch (Zeile 5 im Tileset: y = 5 * 32 = 160, Spalte 2: x = 64) */
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){64, 160, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){0, 100, 0, 255});
            return;
/* WALK-END: draw-tile */

        case TILE_PATH:
            /* Erdweg/Pfad */
            if (tex_dirt.id != 0)
                DrawTexturePro(tex_dirt, (Rectangle){0, 128, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){139, 119, 101, 255});
            return;

        case TILE_FLOWER:
            /* Blumenwiese: Gras + rosa Blumen (Zeile 6 im Tileset: y = 6 * 32 = 192) */
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){160, 192, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){255, 182, 193, 255});
            return;

        case TILE_BUSH:
            /* Kleiner Busch auf Gras (dunkelgruen) */
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){32, 160, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){0, 128, 0, 255});
            return;

        case TILE_ROCK:
            /* Felsen auf Gras */
            if (tex_grass.id != 0)
                DrawTexturePro(tex_grass, grass_src, dest, (Vector2){0, 0}, 0, WHITE);
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){0, 256, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
            else
                draw_fallback_tile(px, py, (Color){128, 128, 128, 255});
            return;

        case TILE_BRIDGE:
            /* Holzbrücke (Holzplanken, Zeile 28 im Tileset: y = 28 * 32 = 896) */
            if (tex_tileset.id != 0)
                DrawTexturePro(tex_tileset, (Rectangle){0, 896, 32, 32}, dest, (Vector2){0, 0}, 0, WHITE);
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

/** Dauer eines Schwerthiebs in Frames (gleicher Wert wie in interaction.c) */
#define SWING_FRAMES 16

/**
 * Zeichnet das Schwert während eines Hiebs als Bogen vor dem Spieler.
 *
 * attack_timer zählt von SWING_FRAMES auf 0 herunter. Daraus wird der
 * Fortschritt des Schwungs berechnet (0.0 = Anfang, 1.0 = Ende):
 *
 *   progress = 1 - attack_timer / SWING_FRAMES
 *
 * Im Tileset zeigt die Klinge nach UNTEN, der Griff ist oben.
 * Das Sprite wird um den Griff gedreht, der in der Mitte des Spielers liegt.
 * raylib dreht im Uhrzeigersinn, also zeigt die Klinge bei
 *   0 Grad nach unten, 90 nach links, 180 nach oben, 270 nach rechts.
 * Der Winkel läuft von (Blickrichtung - 60) bis (Blickrichtung + 60) Grad.
 */
static void draw_sword_swing(Player *player, int px, int py)
{
    if (player->attack_timer <= 0 || tex_tileset.id == 0)
    {
        return;
    }

    /* Blickrichtung als Winkel (Richtung, in die die Klinge zeigen soll) */
    float base_angle = 0;
    switch (player->facing)
    {
        case DIR_DOWN:  base_angle = 0;   break;
        case DIR_LEFT:  base_angle = 90;  break;
        case DIR_UP:    base_angle = 180; break;
        case DIR_RIGHT: base_angle = 270; break;
    }

    float progress = 1.0f - (float)player->attack_timer / SWING_FRAMES;
    float angle = base_angle - 60 + 120 * progress;

    /* Etwas größer als eine Kachel, damit der Schwung gut zu sehen ist.
     * Drehpunkt ist der Griff (oben in der Mitte des Sprites). */
    float size = TILE_SIZE * 1.3f;
    Rectangle dest = { px + TILE_SIZE / 2, py + TILE_SIZE / 2, size, size };
    Vector2 origin = { size / 2, 6 };
    DrawTexturePro(tex_tileset, ICON_SWORD, dest, origin, angle, WHITE);
}

/**
 * Zeichnet den Spieler an der angegebenen Pixel-Position.
 *
 * @param player Zeiger auf den Spieler
 * @param px Bildschirm-X in Pixeln (linke Kante)
 * @param py Bildschirm-Y in Pixeln (obere Kante)
 */
static void draw_player(Player *player, int px, int py)
{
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

    /* Nach einem Treffer blinkt der Spieler: abwechselnd vier Frames sichtbar, vier unsichtbar */
    if (player->hurt_timer > 0 && (player->hurt_timer / 4) % 2 == 0)
    {
        return;
    }

    /* Schwerthieb hinter der Figur zeichnen, wenn nach oben geschlagen wird */
    if (player->facing == DIR_UP)
    {
        draw_sword_swing(player, px, py);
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

    /* In alle anderen Richtungen liegt der Schwung VOR der Figur */
    if (player->facing != DIR_UP)
    {
        draw_sword_swing(player, px, py);
    }
}

/**
 * Liefert das Spritesheet für eine Figur (NPC oder Gegner).
 *
 * Welches Bild benutzt wird, steht im Sprite-Namen aus entities.txt
 * (z.B. "npc2" oder "bat"). strstr() prüft, ob der Name den Text enthält.
 *
 * @return Pointer auf die Textur, oder NULL (Items, fehlende Datei)
 */
static Texture2D *sheet_for_entity(Entity *entity)
{
    Texture2D *sheet = NULL;

    if (entity->type == ENTITY_NPC)
    {
        if (strstr(entity->sprite, "npc1") != NULL)      sheet = &tex_npc[0];
        else if (strstr(entity->sprite, "npc2") != NULL) sheet = &tex_npc[1];
        else if (strstr(entity->sprite, "npc3") != NULL) sheet = &tex_npc[2];
        else if (strstr(entity->sprite, "npc4") != NULL) sheet = &tex_npc[3];
        else                                             sheet = &tex_npc[4];
    }
    else if (entity->type == ENTITY_ENEMY)
    {
        if (strstr(entity->sprite, "bat") != NULL)          sheet = &tex_enemy_bat;
        else if (strstr(entity->sprite, "pumpkin") != NULL) sheet = &tex_enemy_pumpkin;
        else                                                sheet = &tex_enemy;
    }

    /* Textur nicht geladen? Dann so tun, als gäbe es keine */
    if (sheet != NULL && sheet->id == 0)
    {
        return NULL;
    }
    return sheet;
}

/**
 * Liefert das Icon (Ausschnitt im Tileset) für ein Item auf der Karte.
 *
 * @return Pointer auf das Rechteck, oder NULL wenn es kein Icon gibt
 */
static const Rectangle *icon_for_entity(Entity *entity)
{
    if (entity->type == ENTITY_ITEM && strstr(entity->sprite, "sword") != NULL)
    {
        return &ICON_SWORD;
    }
    return NULL;
}

/**
 * Zeichnet eine Entity an der angegebenen Pixel-Position.
 *
 * @param entity Zeiger auf die Entity
 * @param px Bildschirm-X in Pixeln (linke Kante)
 * @param py Bildschirm-Y in Pixeln (obere Kante)
 */
static void draw_entity(Entity *entity, int px, int py)
{
    Rectangle dest = { px, py, TILE_SIZE, TILE_SIZE };
    Texture2D *sheet = sheet_for_entity(entity);
    const Rectangle *item_rect = icon_for_entity(entity);

    if (sheet != NULL)
    {
        /* NPCs: Idle-Frame (Mitte = 1), Gegner: animiert */
        int frame = (entity->type == ENTITY_NPC) ? 1 : anim_frame;
        Rectangle src = get_char_sprite_rect(DIR_DOWN, frame);

        /* Getroffen? Dann rot blinken: alle 3 Frames umschalten */
        Color tint = WHITE;
        if (entity->hit_timer > 0 && (entity->hit_timer / 3) % 2 == 0)
        {
            tint = (Color){255, 60, 60, 255};
        }
        DrawTexturePro(*sheet, src, dest, (Vector2){0, 0}, 0, tint);
    }
    else if (item_rect != NULL && tex_tileset.id != 0)
    {
        /*
         * Item aus Tileset, das sanft auf und ab schwebt.
         *
         * sinf() pendelt zwischen -1 und +1. frame_counter / 60.0 sind die
         * Sekunden seit Spielstart (bei 60 Frames pro Sekunde).
         * Mal 4 Pixel ergibt ein Schweben von +-4 Pixeln.
         */
        float seconds = frame_counter / 60.0f;
        float bob = sinf(seconds * 3.0f) * 4.0f;

        /* Schatten am Boden (wird kleiner, wenn das Item höher schwebt) */
        DrawEllipse(px + TILE_SIZE / 2, py + TILE_SIZE - 6,
                    12 + bob / 2, 4, (Color){0, 0, 0, 90});

        dest.y += bob - 4;
        DrawTexturePro(tex_tileset, *item_rect, dest, (Vector2){0, 0}, 0, WHITE);
    }
    else
    {
        /* Fallback: farbiges Kästchen mit Symbol */
        Color color = MAGENTA;
        const char *symbol = "?";
        switch (entity->type)
        {
            case ENTITY_NPC:   color = BLUE;   symbol = "N"; break;
            case ENTITY_ENEMY: color = RED;    symbol = "!"; break;
            case ENTITY_ITEM:  color = YELLOW; symbol = "*"; break;
        }
        draw_fallback_tile(px, py, color);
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
 *   pixel = (tile - kamera) * TILE_SIZE    (siehe to_screen_x)
 *
 * Gegen Ende ihrer Lebenszeit werden Partikel durchsichtig:
 *   alpha = 255 * life / max_life   (255 = voll sichtbar, 0 = unsichtbar)
 */
static void draw_particles(Node *particles)
{
    Node *curr = particles;
    while (curr != NULL)
    {
        Particle *p = (Particle *)curr->data;

        int px = to_screen_x(p->x);
        int py = to_screen_y(p->y);
        unsigned char alpha = (unsigned char)(255 * p->life / p->max_life);

        DrawRectangle(px - (int)(p->size / 2), py - (int)(p->size / 2),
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
 * LISTEN-OVERLAY (Taste L)
 * =============================================================================
 *
 * Zeigt die Entity-Liste so, wie sie im Speicher aussieht:
 *
 *   game->entities -> [Node] -> [Node] -> [Node] -> NULL
 *                       |         |         |
 *                       v         v         v
 *                     Entity    Entity    Entity   (in der Spielwelt)
 *
 * Jedes Kästchen ist ein Node. Die dünne Linie vom Kästchen zur Figur
 * ist der data-Pointer des Nodes. Wird ein Gegner besiegt, verschwindet
 * sein Kästchen aus der Kette: delete_from_list() + free_entity().
 */

/** Overlay an/aus (Taste L) */
static bool show_list_overlay = false;

/** Wie viele Frames die Meldung "delete_from_list()" noch sichtbar ist */
static int delete_message_timer = 0;

/** Listenlänge im letzten Frame (um Löschungen zu bemerken) */
static int last_entity_count = -1;

/* Maße eines Node-Kästchens in Pixeln */
#define NODE_BOX_W 66
#define NODE_BOX_H 78
#define NODE_ARROW_W 22

/* WALK-BEGIN: count-nodes */
/** Zählt die Nodes einer Liste (ein einfacher Durchlauf) */
static int count_nodes(Node *list)
{
    int count = 0;
    for (Node *curr = list; curr != NULL; curr = curr->next)
    {
        count++;
    }
    return count;
}
/* WALK-END: count-nodes */

/** Zeichnet einen Pfeil nach rechts von (x, y) aus, Länge NODE_ARROW_W */
static void draw_arrow_right(int x, int y, Color color)
{
    DrawLine(x + 2, y, x + NODE_ARROW_W - 4, y, color);
    DrawTriangle((Vector2){x + NODE_ARROW_W - 2, y},
                 (Vector2){x + NODE_ARROW_W - 9, y - 5},
                 (Vector2){x + NODE_ARROW_W - 9, y + 5}, color);
}

/**
 * Zeichnet ein Node-Kästchen mit Mini-Bild, Typ und Adresse.
 */
static void draw_node_box(Entity *e, Node *node, int x, int y, Color border)
{
    DrawRectangle(x, y, NODE_BOX_W, NODE_BOX_H, (Color){20, 20, 30, 230});
    DrawRectangleLines(x, y, NODE_BOX_W, NODE_BOX_H, border);

    /* Mini-Bild der Entity (32x32 Pixel, wie im Spiel) */
    Rectangle dest = { x + (NODE_BOX_W - 36) / 2, y + 4, 36, 36 };
    Texture2D *sheet = sheet_for_entity(e);
    const Rectangle *icon = icon_for_entity(e);
    if (sheet != NULL)
    {
        DrawTexturePro(*sheet, get_char_sprite_rect(DIR_DOWN, 1), dest, (Vector2){0, 0}, 0, WHITE);
    }
    else if (icon != NULL)
    {
        DrawTexturePro(tex_tileset, *icon, dest, (Vector2){0, 0}, 0, WHITE);
    }

    /* Typ als Text */
    const char *type_name = "?";
    switch (e->type)
    {
        case ENTITY_NPC:   type_name = "NPC";   break;
        case ENTITY_ENEMY: type_name = "ENEMY"; break;
        case ENTITY_ITEM:  type_name = "ITEM";  break;
    }
    draw_text(type_name, x + 5, y + 42, 18, border);

    /*
     * Die letzten 4 Hex-Ziffern der Node-Adresse, z.B. "..a3f0".
     * %p gibt einen Pointer als Hex-Zahl aus. Die ganze Adresse wäre zu
     * lang, aber die Endung zeigt: Jeder Node liegt woanders auf dem Heap.
     */
    char address[32];
    snprintf(address, sizeof(address), "%p", (void *)node);
    size_t len = strlen(address);
    char short_address[16];
    snprintf(short_address, sizeof(short_address), "..%s", (len > 4) ? address + len - 4 : address);
    draw_text(short_address, x + 5, y + 60, 16, (Color){150, 150, 160, 255});
}

/**
 * Zeichnet das komplette Listen-Overlay.
 */
static void draw_list_overlay(Game *game)
{
    Color text_color = (Color){230, 230, 230, 255};
    Color arrow_color = (Color){200, 200, 200, 255};

    /* Löschung bemerkt? Dann kurz eine Meldung anzeigen */
    int entity_count = count_nodes(game->entities);
    if (last_entity_count >= 0 && entity_count < last_entity_count)
    {
        delete_message_timer = 120;  /* 2 Sekunden bei 60 FPS */
    }
    last_entity_count = entity_count;

    /* Halbtransparenter Hintergrund oben, so hoch wie nötig:
     * Wie viele Kästchen passen in eine Zeile, wie viele Zeilen braucht es? */
    int per_row = (WINDOW_WIDTH - 32) / (NODE_BOX_W + NODE_ARROW_W);
    int rows = (entity_count + 1 + per_row - 1) / per_row;   /* +1 für den Kopf */
    if (rows < 1) rows = 1;
    int panel_h = rows * (NODE_BOX_H + 12) + 80;
    DrawRectangle(0, 0, WINDOW_WIDTH, panel_h, (Color){0, 0, 0, 170});

    /* Start: der Listenkopf */
    int x = 16;
    int y = 40;
    draw_text("game->entities", x, 10, 24, (Color){255, 220, 100, 255});
    DrawRectangle(x, y + NODE_BOX_H / 2 - 8, 14, 14, (Color){255, 220, 100, 255});
    draw_arrow_right(x + 14, y + NODE_BOX_H / 2, arrow_color);
    x += 14 + NODE_ARROW_W;

    /* Die Liste durchlaufen - genau wie überall sonst im Spiel */
    Node *curr = game->entities;
    while (curr != NULL)
    {
        Entity *e = (Entity *)curr->data;

        /* Kein Platz mehr in der Zeile? Dann in die nächste Zeile */
        if (x + NODE_BOX_W + NODE_ARROW_W > WINDOW_WIDTH - 16)
        {
            x = 16;
            y += NODE_BOX_H + 12;
        }

        /* Rahmenfarbe nach Typ: Gegner rot, Items gold, NPCs blau */
        Color border = (Color){120, 180, 255, 255};
        if (e->type == ENTITY_ENEMY) border = (Color){255, 100, 100, 255};
        if (e->type == ENTITY_ITEM)  border = (Color){255, 215, 0, 255};

        draw_node_box(e, curr, x, y, border);

        /* data-Pointer: Linie vom Kästchen zur Figur in der Welt */
        int ex = to_screen_x(e->draw_x) + TILE_SIZE / 2;
        int ey = to_screen_y(e->draw_y) + TILE_SIZE / 2;
        if (is_on_screen(ex, ey) && ey > panel_h)
        {
            Color line = border;
            line.a = 140;
            DrawLine(x + NODE_BOX_W / 2, y + NODE_BOX_H, ex, ey, line);
            DrawCircle(ex, ey, 4, line);
        }

        /* next-Pointer: Pfeil zum nächsten Kästchen */
        draw_arrow_right(x + NODE_BOX_W, y + NODE_BOX_H / 2, arrow_color);
        x += NODE_BOX_W + NODE_ARROW_W;

        curr = curr->next;
    }

    /* Ende der Liste */
    draw_text("NULL", x + 2, y + NODE_BOX_H / 2 - 12, 24, (Color){160, 160, 160, 255});

    /* Zweite Liste: Partikel (nur die Anzahl, es sind zu viele zum Zeichnen) */
    char info[96];
    snprintf(info, sizeof(info), "game->entities: %d Nodes     game->particles: %d Nodes",
             entity_count, count_nodes(game->particles));
    draw_text(info, 16, panel_h - 30, 22, text_color);

    /* Meldung nach einer Löschung */
    if (delete_message_timer > 0)
    {
        delete_message_timer--;
        const char *msg = "delete_from_list() + free_entity()";
        int msg_w = (int)MeasureTextEx(game_font, msg, 24, 2.4f).x;
        draw_text(msg, WINDOW_WIDTH - 16 - msg_w, 10, 24, (Color){255, 120, 120, 255});
    }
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
    /* WALK-BEGIN: init-window */
    /* Fenster konfigurieren, mit Resize. Neu: | ist das bitweise ODER (nicht ||): beide Optionen gelten */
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

    /* Audio initialisieren und Musik starten */
    audio_init();
    audio_play_music("overworld");
    /* WALK-END: init-window */

#ifdef PLATFORM_WEB  /* Neu: #ifdef: Zeilen bis #endif nur übersetzen, wenn der Name definiert ist (Web-Build) */
    /* Browser: feste Groesse (die Seite skaliert per CSS), ESC beendet nichts */
    ClearWindowState(FLAG_WINDOW_RESIZABLE);
    SetWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    SetExitKey(KEY_NULL);
#endif

    printf("raylib initialisiert: %dx%d Fenster\n", WINDOW_WIDTH, WINDOW_HEIGHT);
    printf("Druecke F fuer Vollbild-Modus, M fuer Musik an/aus\n");
}

/**
 * Rendert einen kompletten Frame.
 *
 * Reihenfolge (wer später zeichnet, liegt obenauf):
 * 0. Musik füttern (audio_update), Zähler, weiche Bewegung, BeginDrawing
 * 1. Map
 * 2. Entities
 * 3. Spieler; 3a obere Kartenschichten, 3b Partikel, 3c Debug-Overlay, 3d SPACE-Hinweis
 * 4. UI: Sieg-/Game-Over-Banner oder Statusleiste; 4b Listen-Overlay
 * 5. Dialog-Box (über allem)
 * Danach wird das Bild auf Fenstergröße skaliert (EndDrawing).
 */
/* WALK-BEGIN: render-frame-audio */
void render_frame(Game *game)
{
    /* Audio-Stream updaten (für Musik) */
    audio_update();
/* WALK-END: render-frame-audio */

    /* Zeitbasis und Animation-Timer updaten */
    frame_counter++;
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

    /* Weiche Bewegung: gezeichnete Positionen ein Stück nachziehen */
    update_smooth_positions(game);
    update_shake(game);

    /* In RenderTexture zeichnen (fixe Auflösung) */
    BeginTextureMode(render_target);

    /* Hintergrund */
    ClearBackground(BLACK);

    /* WALK-BEGIN: render-order */
    /* 1. Map rendern */
    /* Extended Map: Tilesets laden falls noch nicht geschehen */
    if (game->map.extended && !extended_map_loaded)
    {
        load_extended_tilesets(&game->map);
    }

    /* Extended Map: Multi-Layer Rendering */
    if (game->map.extended && extended_map_loaded)
    {
        render_extended_layers(&game->map, false);
    }
    else
    {
        /* WALK-BEGIN: draw-map-loop */
        /* Standard-Rendering mit Autotiling (alte .txt-Maps, ohne weiche Kamera) */
        for (int y = 0; y < SCREEN_TILES_Y; y++)
        {
            for (int x = 0; x < SCREEN_TILES_X; x++)
            {
                int world_x = game->camera.x + x;
                int world_y = game->camera.y + y;
                draw_tile_autotile(&game->map, world_x, world_y, x, y);
            }
        }
        /* WALK-END: draw-map-loop */
    }

    /* WALK-BEGIN: draw-entities-loop */
    /* 2. Entities rendern (an ihrer gezeichneten, weichen Position) */
    Node *curr = game->entities;
    while (curr != NULL)
    {
        Entity *e = (Entity *)curr->data;

        int px = to_screen_x(e->draw_x);
        int py = to_screen_y(e->draw_y);

        if (is_on_screen(px, py))
        {
            draw_entity(e, px, py);
        }

        curr = curr->next;
    }
    /* WALK-END: draw-entities-loop */

    /* 3. Spieler rendern */
    draw_player(&game->player, to_screen_x(player_draw_x), to_screen_y(player_draw_y));
    /* WALK-END: render-order */

    /* 3a. Obere Map-Layer (Baumkronen, Dächer) ÜBER den Figuren */
    if (game->map.extended && extended_map_loaded)
    {
        render_extended_layers(&game->map, true);
    }

    /* 3b. Partikel (über allem in der Welt, unter dem HUD) */
    draw_particles(game->particles);

    /* 3c. Debug-Overlay für Collision (Toggle mit C-Taste) */
    if (debug_collision)
    {
        for (int y = 0; y < SCREEN_TILES_Y; y++)
        {
            for (int x = 0; x < SCREEN_TILES_X; x++)
            {
                int world_x = game->camera.x + x;
                int world_y = game->camera.y + y;
                int px = to_screen_x(world_x);
                int py = to_screen_y(world_y);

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
                int px = to_screen_x(e->draw_x) + TILE_SIZE / 2;
                int py = to_screen_y(e->draw_y) - 10;

                /* Hintergrund für bessere Lesbarkeit */
                DrawRectangle(px - 45, py - 5, 90, 28, (Color){0, 0, 0, 180});
                draw_text("SPACE", px - 38, py, 24, (Color){255, 255, 100, 255});
                break;
            }
            npc_check = npc_check->next;
        }
    }

    /* 4. UI/Status */
    if (game->victory)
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
        draw_particles(game->particles);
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
        /* WALK-BEGIN: hud */
        /* Status-Bar unten, halbtransparent. (Color){r, g, b, a}: Rot, Grün, Blau, Deckkraft (0 bis 255) */
        DrawRectangle(0, WINDOW_HEIGHT - 55, WINDOW_WIDTH, 55, (Color){0, 0, 0, 150});

        int x_offset = 20;
        int icon_y = WINDOW_HEIGHT - 48;

        /* Lebenspunkte als Zahl ganz links */
        const char *life_text = TextFormat("Leben: %d", game->player.hp);
        draw_text(life_text, x_offset, WINDOW_HEIGHT - 42, 32, RED);
        x_offset += (int)MeasureTextEx(game_font, life_text, 32, 3.2f).x + 20;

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
            /* Item aus der Liste holen. Der Typ InventoryItem steht
             * in dialog.h, gleich neben den Inventar-Funktionen. */
            InventoryItem *item = (InventoryItem *)inv->data;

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

        /* Siege-Zähler rechtsbündig: Totenkopf + Zahl. Neu: snprintf ist printf für ein char-Array.
         * sizeof(kills_text) begrenzt die Länge: Zu langer Text wird abgeschnitten, nichts läuft über. */
        char kills_text[16];
        snprintf(kills_text, sizeof(kills_text), "x %d", game->player.kills);
        int text_w = (int)MeasureTextEx(game_font, kills_text, 32, 3.2f).x;
        int kills_x = WINDOW_WIDTH - 20 - text_w;
        draw_text(kills_text, kills_x, WINDOW_HEIGHT - 42, 32, (Color){255, 120, 120, 255});
        draw_icon(&ICON_SKULL, kills_x - 48, icon_y);

        /* Schrittzaehler in der Mitte der Statusleiste */
        draw_text(TextFormat("Schritte: %d", game->player.steps), 400, WINDOW_HEIGHT - 42, 32, (Color){220, 220, 220, 255});

        /* Wie viele Gegner sind noch in der Liste? */
        draw_text(TextFormat("Gegner: %d", count_enemies(game->entities)), 720, WINDOW_HEIGHT - 42, 32, (Color){220, 220, 220, 255});
        /* WALK-END: hud */
    }

    /* 4b. Listen-Overlay (Taste L) */
    if (show_list_overlay)
    {
        draw_list_overlay(game);
    }
    else
    {
        last_entity_count = -1;  /* beim Einschalten neu zählen */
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
    audio_cleanup();
    UnloadRenderTexture(render_target);
    unload_all_sprites();
    CloseWindow();
    printf("raylib beendet.\n");
}

/** Bewegungs-Cooldown Counter */
static int move_cooldown = 0;
/* WALK-BEGIN: move-delay */
#ifndef MOVE_DELAY  /* Neu: nur wenn noch nicht definiert (-DMOVE_DELAY=4 definiert ihn vorher), siehe game.c */
#define MOVE_DELAY 6  /* Frames zwischen Bewegungen (bei 60 FPS = 10 Bewegungen/Sek) */
#endif
/* WALK-END: move-delay */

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

#ifndef PLATFORM_WEB  /* im Browser uebernimmt die Seite das Vollbild */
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
#endif /* PLATFORM_WEB */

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

    /* Listen-Overlay mit L-Taste */
    if (IsKeyPressed(KEY_L))
    {
        show_list_overlay = !show_list_overlay;
    }

    /* WALK-BEGIN: get-input-move */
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

        /* WALK-BEGIN: step-sound */
        /* Schritt-Sound bei Bewegung */
        if (moved)
        {
            audio_play_sfx("step");
            player_is_moving = true;
            player_idle_counter = 10;  /* 10 Frames bewegend bleiben */
        }
        /* WALK-END: step-sound */
    }
    /* WALK-END: get-input-move */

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
#ifndef PLATFORM_WEB  /* im Browser gibt es kein "Beenden" */
    if (IsKeyPressed(KEY_Q) || IsKeyPressed(KEY_ESCAPE))
    {
        input.quit = true;
    }
#endif
    if (IsKeyPressed(KEY_R))
    {
        input.restart = true;
    }

    return input;
}
