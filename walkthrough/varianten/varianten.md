# Web-Varianten

Jede Variante ist ein eigener Web-Build des Spiels (`tools/web/build-all.sh`). Eine Variante besteht aus
`<name>.defs` (`-D`-Flags für den Compiler), `<name>.patch` (Änderung am Quelltext gegen `walk-00`) oder beidem.
Die maschinenlesbaren Angaben (Titel, Kartengröße, editierbare Dateien) stehen in `varianten.json`.

| Name | Art | Zweck | Erwartete Wirkung |
|---|---|---|---|
| `original` | – | Das Spiel unverändert (Stand `walk-00`) | Große .emap-Karte (60 x 60), Musik, Schritte, `MOVE_DELAY 8` (7,5 Schritte/s) |
| `ascii-karte` | defs | Kapitel 2: Karte aus einer Textdatei | `walk_karte.txt` (60 x 36) und `entities_ascii.txt`. Karte und Entities im Browser editierbar |
| `k1-schnell` | defs `-DMOVE_DELAY=3` | Kapitel 1: eine Zahl ändert das Tempo | Figur läuft mehr als doppelt so schnell (20 Schritte/s) |
| `k1-stumm` | patch | Kapitel 1: ohne `audio_update()` | Musik ist **völlig stumm**, Soundeffekte (Schritte, Hiebe) bleiben hörbar |
| `k2-wasser` | patch + defs | Kapitel 2: ein `case` in `map_is_solid` | Auf der Textkarte lässt sich durch Wasser laufen |
| `k4-geist` | patch | Kapitel 4: Node bleibt in der Liste | `delete_from_list` und `free_entity` sind auskommentiert; besiegte Gegner bleiben als graue Geister, ihr Node bleibt in der L-Ansicht |

Bearbeitbar im Browser (`varianten.json`, Feld `dateien`):

- emap-Varianten: `full-fancy/data/entities.txt` (die `.emap`-Karte ist nicht von Hand editierbar)
- Textkarten-Varianten: `assets/maps/walk_karte.txt` und `full-fancy/data/entities_ascii.txt`
