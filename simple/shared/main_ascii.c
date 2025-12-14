/**
 * @file main_ascii.c
 * @brief Einstiegspunkt fuer das ASCII-Terminal-Frontend
 *
 * Dieses Programm startet das Spiel im Terminal-Modus.
 * Es funktioniert im CS50 Codespace ohne zusaetzliche Bibliotheken.
 *
 * KOMPILIEREN:
 *   make ascii-live   (vor Live-Coding)
 *   make ascii-ref    (nach Live-Coding)
 *
 * STARTEN:
 *   ./game_ascii
 *
 * STEUERUNG:
 *   - WASD oder Pfeiltasten: Bewegen
 *   - Q: Beenden
 *   - R: Neustarten (bei Game Over)
 */

#include <stdio.h>
#include "game.h"

/**
 * Hauptfunktion - Einstiegspunkt des Programms.
 *
 * Der Game Loop ist das Herzstueck jedes Spiels:
 *
 * 1. INIT: Spiel initialisieren (Map laden, Spieler setzen)
 * 2. LOOP: Wiederholen bis Spielende:
 *    a) INPUT: Eingaben lesen
 *    b) UPDATE: Spielzustand aktualisieren
 *    c) RENDER: Frame zeichnen
 * 3. CLEANUP: Ressourcen freigeben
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
