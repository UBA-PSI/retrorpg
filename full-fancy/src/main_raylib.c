/**
 * @file main_raylib.c
 * @brief Einstiegspunkt für das raylib-Grafik-Frontend
 *
 * Dieses Programm startet das Spiel mit grafischer Oberfläche.
 * Es benötigt die raylib-Bibliothek.
 *
 * VORAUSSETZUNG:
 *   - macOS: brew install raylib
 *   - Linux: apt install libraylib-dev
 *
 * KOMPILIEREN:
 *   make raylib
 *
 * STARTEN (im Verzeichnis full-fancy/):
 *   ./game_fancy
 *
 * STEUERUNG:
 *   - WASD oder Pfeiltasten: Bewegen
 *   - SPACE/Enter: Mit NPC sprechen, Dialog schliessen,
 *                  mit Schwert: zuschlagen (Gegner brauchen 2 Treffer)
 *   - R: Neustarten (bei Game Over oder Sieg)
 *   - F: Vollbild, M: Musik an/aus
 *   - C: Debug-Ansicht (Kollisionen, Koordinaten, FPS)
 *   - L: Listen-Overlay (zeigt die Entity-Liste als Kette von Nodes)
 *   - Q oder ESC: Beenden
 *
 * - Diese Version zeigt hübsche Sprites (falls vorhanden)
 * - Ohne Sprites werden farbige Rechtecke als Fallback gezeichnet
 * - Der Game Loop ist identisch zur ASCII-Version
 */

#include <stdio.h>
#include "game.h"

/**
 * Hauptfunktion - Einstiegspunkt des Programms.
 *
 * Der Game Loop ist identisch zur ASCII-Version - nur das
 * Rendering ist unterschiedlich (dank der Abstraktion durch
 * render_init/render_frame/render_cleanup).
 *
 * @param argc Anzahl der Kommandozeilen-Argumente (nicht verwendet)
 * @param argv Array der Argumente (nicht verwendet)
 * @return 0 bei Erfolg, 1 bei Fehler
 */
int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    /*
     * =========================================================================
     * PHASE 1: INITIALISIERUNG
     * =========================================================================
     */

    /* WALK-BEGIN: main-init */
    Game game;

    /* Spiel initialisieren */
    if (!game_init(&game))
    {
        fprintf(stderr, "Fehler: Spiel konnte nicht initialisiert werden.\n");
        fprintf(stderr, "Stelle sicher, dass assets/maps/samplemap.emap existiert.\n");
        return 1;
    }

    /* Rendering initialisieren (raylib-Fenster öffnen) */
    render_init();
    /* WALK-END: main-init */

    /*
     * =========================================================================
     * PHASE 2: GAME LOOP
     * =========================================================================
     *
     * raylib verwendet SetTargetFPS(60), daher läuft der Loop
     * automatisch mit ca. 60 FPS.
     */
    /* WALK-BEGIN: game-loop */
    while (game.running)
    {
        Input input = get_input();
        game_update(&game, input);
        render_frame(&game);
    }
    /* WALK-END: game-loop */

    /*
     * =========================================================================
     * PHASE 3: AUFRÄUMEN
     * =========================================================================
     */

    render_cleanup();
    game_cleanup(&game);
    printf("Spiel beendet.\n");

    return 0;
}
