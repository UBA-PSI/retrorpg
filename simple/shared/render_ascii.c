/**
 * @file render_ascii.c
 * @brief ASCII-Terminal-Frontend
 *
 * Dieses Frontend rendert das Spiel im Terminal mit ANSI-Escape-Codes.
 * Es verwendet KEINE ncurses-Bibliothek fuer maximale Portabilitaet
 * (funktioniert im CS50 Codespace ohne zusaetzliche Dependencies).
 *
 * TILE-GROESSE: 3 Zeichen breit x 2 Zeichen hoch
 * Das ermoeglicht die Darstellung der Spieler-Blickrichtung.
 *
 * - ANSI-Escape-Codes beginnen mit \033[ (ESC + [)
 * - Terminal wird in "Raw Mode" gesetzt fuer sofortige Tastenerkennung
 */

/* Feature-Test-Makro fuer usleep() - MUSS vor allen Includes stehen */
#define _DEFAULT_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include "game.h"
#include "entity.h"

/*
 * =============================================================================
 * KONSTANTEN
 * =============================================================================
 */

/** Breite eines Tiles in Zeichen */
#define TILE_CHAR_WIDTH 3

/** Hoehe eines Tiles in Zeichen */
#define TILE_CHAR_HEIGHT 2

/*
 * =============================================================================
 * ANSI-ESCAPE-CODES
 * =============================================================================
 */

/* Reset alle Attribute */
#define ANSI_RESET      "\033[0m"

/* Vordergrund-Farben (30-37) */
#define ANSI_RED        "\033[31m"
#define ANSI_GREEN      "\033[32m"
#define ANSI_YELLOW     "\033[33m"
#define ANSI_CYAN       "\033[36m"

/* Helle Vordergrund-Farben (90-97) */
#define ANSI_BRIGHT_BLACK   "\033[90m"
#define ANSI_BRIGHT_GREEN   "\033[92m"
#define ANSI_BRIGHT_YELLOW  "\033[93m"
#define ANSI_BRIGHT_BLUE    "\033[94m"
#define ANSI_BRIGHT_CYAN    "\033[96m"

/* Hintergrund-Farben (40-47) */
#define ANSI_BG_BLACK   "\033[40m"
#define ANSI_BG_BLUE    "\033[44m"

/* Cursor-Steuerung */
#define ANSI_CLEAR      "\033[2J"
#define ANSI_HOME       "\033[H"
#define ANSI_HIDE_CURSOR "\033[?25l"
#define ANSI_SHOW_CURSOR "\033[?25h"

/*
 * =============================================================================
 * TERMINAL-KONFIGURATION
 * =============================================================================
 */

static struct termios original_termios;
static bool terminal_modified = false;

static void enable_raw_mode(void)
{
    tcgetattr(STDIN_FILENO, &original_termios);
    terminal_modified = true;

    struct termios raw = original_termios;
    raw.c_iflag &= ~(ICRNL | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_lflag &= ~(ECHO | ICANON | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

static void disable_raw_mode(void)
{
    if (terminal_modified)
    {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
        printf(ANSI_SHOW_CURSOR);
        fflush(stdout);
        terminal_modified = false;
    }
}

/*
 * =============================================================================
 * TILE-RENDERING
 * =============================================================================
 */

static void draw_tile(TileType tile, int screen_x, int screen_y)
{
    int char_x = screen_x * TILE_CHAR_WIDTH + 1;
    int char_y = screen_y * TILE_CHAR_HEIGHT + 1;

    /* Zeile 1 des Tiles */
    printf("\033[%d;%dH", char_y, char_x);

    switch (tile)
    {
        case TILE_GRASS:
            printf(ANSI_GREEN ANSI_BG_BLACK " . " ANSI_RESET);
            break;
        case TILE_WALL:
            printf(ANSI_BRIGHT_BLACK "###" ANSI_RESET);
            break;
        case TILE_TREE:
            printf(ANSI_BRIGHT_GREEN "/|\\" ANSI_RESET);
            break;
        case TILE_WATER:
            printf(ANSI_BRIGHT_BLUE ANSI_BG_BLUE "~~~" ANSI_RESET);
            break;
        default:
            printf(ANSI_BRIGHT_BLACK "???" ANSI_RESET);
            break;
    }

    /* Zeile 2 des Tiles */
    printf("\033[%d;%dH", char_y + 1, char_x);

    switch (tile)
    {
        case TILE_GRASS:
            printf(ANSI_GREEN ANSI_BG_BLACK ". ." ANSI_RESET);
            break;
        case TILE_WALL:
            printf(ANSI_BRIGHT_BLACK "###" ANSI_RESET);
            break;
        case TILE_TREE:
            printf(ANSI_YELLOW " | " ANSI_RESET);
            break;
        case TILE_WATER:
            printf(ANSI_BRIGHT_BLUE ANSI_BG_BLUE "~~~" ANSI_RESET);
            break;
        default:
            printf(ANSI_BRIGHT_BLACK "???" ANSI_RESET);
            break;
    }
}

static void draw_player(Direction facing, int screen_x, int screen_y, bool has_sword)
{
    int char_x = screen_x * TILE_CHAR_WIDTH + 1;
    int char_y = screen_y * TILE_CHAR_HEIGHT + 1;

    const char *color = has_sword ? ANSI_BRIGHT_CYAN : ANSI_BRIGHT_YELLOW;

    printf("\033[%d;%dH", char_y, char_x);

    switch (facing)
    {
        case DIR_UP:    printf("%s/^\\" ANSI_RESET, color); break;
        case DIR_DOWN:  printf("%s(o)" ANSI_RESET, color); break;
        case DIR_LEFT:  printf("%s<o|" ANSI_RESET, color); break;
        case DIR_RIGHT: printf("%s|o>" ANSI_RESET, color); break;
    }

    printf("\033[%d;%dH", char_y + 1, char_x);

    switch (facing)
    {
        case DIR_UP:    printf("%s|X|" ANSI_RESET, color); break;
        case DIR_DOWN:  printf("%s/X\\" ANSI_RESET, color); break;
        case DIR_LEFT:  printf("%s/X " ANSI_RESET, color); break;
        case DIR_RIGHT: printf("%s X\\" ANSI_RESET, color); break;
    }
}

static void draw_entity(Entity *entity, int screen_x, int screen_y)
{
    int char_x = screen_x * TILE_CHAR_WIDTH + 1;
    int char_y = screen_y * TILE_CHAR_HEIGHT + 1;

    printf("\033[%d;%dH", char_y, char_x);

    switch (entity->type)
    {
        case ENTITY_NPC:   printf(ANSI_CYAN "(^)" ANSI_RESET); break;
        case ENTITY_ENEMY: printf(ANSI_RED ">O<" ANSI_RESET); break;
        case ENTITY_ITEM:  printf(ANSI_BRIGHT_YELLOW ".*." ANSI_RESET); break;
    }

    printf("\033[%d;%dH", char_y + 1, char_x);

    switch (entity->type)
    {
        case ENTITY_NPC:   printf(ANSI_CYAN "/|\\" ANSI_RESET); break;
        case ENTITY_ENEMY: printf(ANSI_RED "\\X/" ANSI_RESET); break;
        case ENTITY_ITEM:
            if (strstr(entity->sprite, "sword") != NULL)
                printf(ANSI_BRIGHT_YELLOW " | " ANSI_RESET);
            else
                printf(ANSI_BRIGHT_YELLOW " * " ANSI_RESET);
            break;
    }
}

/*
 * =============================================================================
 * RENDER-INTERFACE IMPLEMENTATION
 * =============================================================================
 */

void render_init(void)
{
    enable_raw_mode();
    printf(ANSI_CLEAR ANSI_HOME ANSI_HIDE_CURSOR);
    fflush(stdout);

    printf("Retro RPG - ASCII Version\n");
    printf("Steuerung: WASD oder Pfeiltasten, Q zum Beenden\n");
    printf("Druecke eine Taste zum Starten...\n");
    fflush(stdout);

    char c;
    while (read(STDIN_FILENO, &c, 1) != 1)
    {
        usleep(10000);
    }

    printf(ANSI_CLEAR ANSI_HOME);
    fflush(stdout);
}

void render_frame(Game *game)
{
    printf(ANSI_HOME);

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

    if (!game->player.alive)
    {
        int char_x = player_screen_x * TILE_CHAR_WIDTH + 1;
        int char_y = player_screen_y * TILE_CHAR_HEIGHT + 1;
        printf("\033[%d;%dH" ANSI_RED "XXX" ANSI_RESET, char_y, char_x);
        printf("\033[%d;%dH" ANSI_RED "XXX" ANSI_RESET, char_y + 1, char_x);
    }
    else
    {
        draw_player(game->player.facing, player_screen_x, player_screen_y,
                    game->player.has_sword);
    }

    /* 4. Status-Zeile */
    int status_y = SCREEN_TILES_Y * TILE_CHAR_HEIGHT + 2;
    printf("\033[%d;1H", status_y);

    if (!game->player.alive)
    {
        printf(ANSI_RED "=== GAME OVER === Druecke R zum Neustarten, Q zum Beenden" ANSI_RESET);
    }
    else
    {
        printf("Position: (%2d,%2d)  ", game->player.x, game->player.y);
        if (game->player.has_sword)
        {
            printf(ANSI_BRIGHT_CYAN "[SCHWERT]" ANSI_RESET "  ");
        }
        printf("Kills: %d  Steuerung: WASD/Pfeile, Q=Beenden", game->player.kills);
    }

    printf("\033[K");
    fflush(stdout);
}

void render_cleanup(void)
{
    printf(ANSI_CLEAR ANSI_HOME);
    disable_raw_mode();
    printf("Spiel beendet. Auf Wiedersehen!\n");
}

Input get_input(void)
{
    Input input = {false, false, false, false, false, false, false};
    char c;

    if (read(STDIN_FILENO, &c, 1) == 1)
    {
        if (c == '\033')
        {
            char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) == 1 &&
                read(STDIN_FILENO, &seq[1], 1) == 1)
            {
                if (seq[0] == '[')
                {
                    switch (seq[1])
                    {
                        case 'A': input.up = true; break;
                        case 'B': input.down = true; break;
                        case 'C': input.right = true; break;
                        case 'D': input.left = true; break;
                    }
                }
            }
        }
        else
        {
            switch (c)
            {
                case 'w': case 'W': input.up = true; break;
                case 's': case 'S': input.down = true; break;
                case 'a': case 'A': input.left = true; break;
                case 'd': case 'D': input.right = true; break;
                case 'q': case 'Q': input.quit = true; break;
                case 'r': case 'R': input.restart = true; break;
                case ' ': case '\n': case '\r': input.action = true; break;
            }
        }
    }

    usleep(50000);  /* 50ms = 20 FPS */
    return input;
}
