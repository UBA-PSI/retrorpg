/**
 * @file main_raylib.c
 * @brief Einstiegspunkt fuer das raylib-Grafik-Frontend
 *
 * Dieses Programm startet das Spiel mit grafischer Oberflaeche.
 * Es benoetigt die raylib-Bibliothek.
 *
 * VORAUSSETZUNG:
 *   - macOS: brew install raylib
 *   - Linux: apt install libraylib-dev
 *
 * KOMPILIEREN:
 *   make raylib-live   (vor Live-Coding)
 *   make raylib-ref    (nach Live-Coding)
 *
 * STARTEN:
 *   ./game_raylib
 *
 * STEUERUNG:
 *   - WASD oder Pfeiltasten: Bewegen
 *   - Q oder ESC: Beenden
 *   - R: Neustarten (bei Game Over)
 *   - F: Vollbild
 *   - M: Musik an/aus
 */

#include <stdio.h>
#include "game.h"

/**
 * Hauptfunktion - Einstiegspunkt des Programms.
 *
 * Der Game Loop ist identisch zur ASCII-Version - nur das
 * Rendering ist unterschiedlich (dank der Abstraktion durch
 * render_init/render_frame/render_cleanup).
 */
int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    /*
     * PHASE 1: INITIALISIERUNG
     */
    Game game;

    if (!game_init(&game))
    {
        fprintf(stderr, "Fehler: Spiel konnte nicht initialisiert werden.\n");
        fprintf(stderr, "Stelle sicher, dass assets/maps/world.txt existiert.\n");
        return 1;
    }

    render_init();

    /*
     * PHASE 2: GAME LOOP
     *
     * raylib verwendet SetTargetFPS(60), daher laeuft der Loop
     * automatisch mit ca. 60 FPS.
     */
    while (game.running)
    {
        Input input = get_input();
        game_update(&game, input);
        render_frame(&game);
    }

    /*
     * PHASE 3: AUFRAEUMEN
     */
    render_cleanup();
    game_cleanup(&game);

    return 0;
}
