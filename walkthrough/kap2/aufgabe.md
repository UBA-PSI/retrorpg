# Kapitel 2: Eigene Insel und ein anderer Busch

Ausgangspunkt: Tag `walk-01` (`git checkout walk-01`).

Für diese Aufgabe benutzen Sie die kleine Textkarte statt der großen `.emap`-Karte:
`make raylib KARTE=ascii`.

## Aufgabe

1. Öffnen Sie `assets/maps/walk_karte.txt`. Jedes Zeichen ist eine Kachel (`.` Gras,
   `~` Wasser, `T` Busch, `=` Brücke, `,` Weg, `S` Start).
2. Zeichnen Sie rechts oberhalb des Starts eine Insel: ein Wasserring, eine Brücke als Zugang und
   ein `T` in der Mitte, zum Beispiel in den Zeilen 6 bis 10, Spalten 12 bis 16 (Ihr Editor zählt ab 1):

   ```
   ~~~~~
   ~...~
   =.T.~
   ~...~
   ~~~~~
   ```

   Achten Sie darauf, dass jede Zeile gleich lang bleibt (60 Zeichen).
3. Öffnen Sie `full-fancy/src/render_raylib.c`, Funktion `draw_tile`, Fall `TILE_TREE`.
   Dort steht ein Rechteck `(Rectangle){0, 160, 32, 32}`: x und y der linken oberen Ecke im
   Tileset, dann Breite und Höhe. Ändern Sie x auf 64 und schauen Sie, welcher Busch erscheint.
4. Bauen und starten Sie:

   ```bash
   cd full-fancy
   make raylib KARTE=ascii
   ./game_fancy
   ```

## Zusatzaufgabe (freiwillig)

Machen Sie Sand (`:`) unbegehbar: Entfernen Sie in `map_is_solid` (Datei `map.c`) die Zeile
`case TILE_SAND:` aus den begehbaren Fällen. Vorschlag: `walkthrough/kap2/zusatz.patch`.

## Musterlösung

`git diff walk-01 walk-02` (Tag `walk-02`).
