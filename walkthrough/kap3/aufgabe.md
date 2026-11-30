# Kapitel 3: Schritte zählen

Ausgangspunkt: Tag `walk-02` (`git checkout walk-02`).

## Aufgabe

1. `full-fancy/src/player.h`: Ergänzen Sie im `struct` `Player` ein Feld `int steps;`
   (mit einem Kommentar, wofür es da ist).
2. `full-fancy/src/player.c`: Setzen Sie `steps` in `player_init` auf 0. Erhöhen Sie es in
   `player_move` nur dann um 1, wenn sich der Spieler wirklich bewegt (im `if`, das das Ziel
   prüft, nicht davor).
3. `full-fancy/src/render_raylib.c`, Marker `hud`: Zeigen Sie in der Mitte der Statusleiste (bei x = 400, links vom Kill-Zähler) den Text
   `Schritte: <Zahl>` an:

   ```c
   draw_text(TextFormat("Schritte: %d", game->player.steps), 400, WINDOW_HEIGHT - 42, 32, (Color){220, 220, 220, 255});
   ```

4. Bauen und starten Sie. Laufen Sie gegen eine Wand: Steigt die Zahl? Sollte sie?

## Zusatzaufgabe (freiwillig)

Starten Sie mit Schwert: Setzen Sie `has_sword` in `player_init` auf `true`.
Vorschlag: `walkthrough/kap3/zusatz.patch`.

## Musterlösung

`git diff walk-02 walk-03` (Tag `walk-03`).
