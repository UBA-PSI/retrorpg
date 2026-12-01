# Werkstatt: kleine Aufgabenkarten (freiwillig)

Jede Karte ist eine kurze Übung auf dem Stand `walk-05` (`git checkout walk-05`). Sie sind zur Inspiration gedacht,
nicht zum Abhaken. Die Datei `NAME.patch` ist die Musterlösung; wer erst selbst probieren will, schaut sie sich nicht an.
Einspielen: `git apply walkthrough/werkstatt/NAME.patch`.

| Karte | Festigt | Stufe | Dauer | Ausgangstag |
|---|---|---|---|---|
| `herzen`: Leben als rote Quadrate statt als Zahl | `for`-Schleife, Struct-Feld `hp`, Koordinaten im HUD | leicht | 15 bis 20 Minuten | `walk-05` |
| `heiltrank`: Ein Trank gibt ein Leben zurück | Item-Zweig mit `strstr`, Daten in `entities.txt`, Obergrenze mit `PLAYER_MAX_HP` | mittel | 25 bis 35 Minuten | `walk-05` |
| `facing-to-delta`: vier `switch`-Kopien durch eine Funktion ersetzen | Pointer als Ausgabeparameter (`int *dx, int *dy`), Duplikate zusammenführen | mittel | 30 bis 40 Minuten | `walk-05` |

Später (noch nicht als Karte): `find_entity_at` überall benutzen statt der Suchschleifen in `game.c` und `render_raylib.c`;
`particles_update` mit `prev`-Zeiger statt `delete_from_list`.

Hinweise zu den Karten:

- **herzen:** Ein Herz ist hier ein Rechteck (`DrawRectangle`), kein Bild. `x_offset` muss hinter den Herzen weitergehen, sonst liegt das
  Schwert-Icon darauf. Zusatz: verlorene Leben als leere Rahmen (`DrawRectangleLines`).
- **heiltrank:** Das Icon liegt im Tileset (Spalte 1, Zeile 123, zwei Fläschchen). Der Trank verschwindet auch bei vollen Leben; wer mag,
  überlegt sich, wie er dann liegen bleiben könnte.
- **facing-to-delta:** Zwei Ergebnisse gehen nicht als Rückgabewert; die Funktion schreibt über Pointer in die Variablen des Aufrufers.
  Der Rückstoß braucht die Gegenrichtung: einfach beide Werte negieren.
