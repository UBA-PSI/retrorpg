# Kapitel 1: Schneller laufen und die Position mitschreiben

Ausgangspunkt: Tag `walk-00` (`git checkout walk-00`).

## Aufgabe

1. Öffnen Sie `full-fancy/src/render_raylib.c` und suchen Sie `MOVE_DELAY`.
   Ändern Sie 8 auf 6. Wie viele Schritte pro Sekunde sind das bei 60 Bildern pro Sekunde?
2. Öffnen Sie `full-fancy/src/game.c`. In `game_update` steht ein Block, der nach einem
   geglückten Schritt eine Staubwolke erzeugt (`particles_dust`). Geben Sie dort mit `printf`
   die neue Position aus:

   ```c
   printf("Spieler bei (%d, %d)\n", game->player.x, game->player.y);
   ```

3. Bauen und starten Sie das Spiel, laufen Sie ein Stück und schauen Sie ins Terminal:

   ```bash
   cd full-fancy
   make raylib
   ./game_fancy
   ```

4. Laufen Sie gegen einen Baum oder eine Wand. Erscheint dann eine Zeile? Warum (nicht)?

## Zusatzaufgabe (freiwillig)

Der Schritt-Ton klingt auch dann, wenn Sie gegen eine Wand laufen. Spielen Sie ihn nur bei einer
echten Bewegung ab: Nehmen Sie den Aufruf aus `get_input` heraus und rufen Sie
`audio_play_sfx("step")` in `game_update` auf, wenn sich die Position wirklich geändert hat.
Vorschlag: `walkthrough/kap1/zusatz.patch` (auf `walk-01` anwenden).

## Musterlösung

`git diff walk-00 walk-01` (Tag `walk-01`).
