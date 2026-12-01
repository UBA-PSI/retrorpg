/**
 * @file main_raylib.c
 * @brief Einstiegspunkt für das raylib-Grafik-Frontend
 *
 * Dieses Programm startet das Spiel mit grafischer Oberfläche.
 * Es benötigt die raylib-Bibliothek.
 *
 * VORAUSSETZUNG:
 *   - macOS: brew install raylib
 *   - Linux: bash tools/install-raylib-linux.sh (baut raylib aus den Quellen)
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
 * - Der Game Loop kennt raylib nicht: Er ruft nur get_input(), game_update() und render_frame() auf.
 *   Dieselbe Schleife läuft in simple/ mit einem Terminal-Frontend.
 */

// Neu: Kommentare mit // kennen Sie, sie gelten bis zum Zeilenende. In diesem Projekt steht fast überall
// die Form /* ... */: Sie gilt bis zum Schlusszeichen und darf über mehrere Zeilen gehen. Beides ist erlaubt.

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "game.h"

/**
 * Hauptfunktion - Einstiegspunkt des Programms.
 *
 * Der Game Loop kennt raylib nicht: Er ruft nur get_input(), game_update()
 * und render_frame() auf. Dieselbe Schleife läuft in simple/ mit einem
 * Terminal-Frontend.
 *
 * @param argc Anzahl der Kommandozeilen-Argumente (nicht verwendet)
 * @param argv Array der Argumente (nicht verwendet)
 * @return 0 bei Erfolg, 1 bei Fehler
 */
int main(int argc, char *argv[])
{
    (void)argc;  /* Neu: (void) sagt dem Compiler, dass der Parameter absichtlich ungenutzt ist (keine Warnung) */
    (void)argv;

    /*
     * =========================================================================
     * PHASE 1: INITIALISIERUNG
     * =========================================================================
     */

    /*
     * Zufallsgenerator EINMAL starten. time(NULL) ist die aktuelle Uhrzeit
     * in Sekunden: so laufen die Gegner bei jedem Start anders.
     * Ohne srand() liefert rand() bei jedem Start dieselbe Folge.
     */
    srand((unsigned int)time(NULL));

    /* WALK-BEGIN: main-init */
    Game game;

    /* Spiel initialisieren */
    if (!game_init(&game))
    {
        fprintf(stderr, "Fehler: Spiel konnte nicht initialisiert werden.\n");  /* stderr: Kanal für Fehlermeldungen, getrennt von stdout */
        fprintf(stderr, "Starten Sie das Spiel im Ordner full-fancy/; den gesuchten Pfad nennt die Meldung oben.\n");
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
