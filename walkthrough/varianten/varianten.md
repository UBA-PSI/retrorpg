# Web-Varianten

Jede Variante ist ein eigener Web-Build des Spiels (`tools/web/build-all.sh`). Eine Variante besteht aus
`<name>.defs` (`-D`-Flags für den Compiler), `<name>.patch` (Änderung am Quelltext gegen `walk-00`) oder beidem.
Die maschinenlesbaren Angaben (Titel, Kartengröße, editierbare Dateien) stehen in `varianten.json`.

Optional steht in `varianten.json` das Feld `"ref"` (ein Git-Stand, z. B. `"walk-05"`). Dann baut `build-all.sh`
diese Variante aus diesem Stand statt aus `HEAD` bzw. `--ref` (Patch und defs der Variante, falls vorhanden, kommen darauf).
`walkthrough/check.sh` baut jeden `ref`-Stand nativ und im Web. Wer mit `--install` ausliefert, baut besser alle Varianten
(ohne `--only`): `varianten.json` im Ziel wird bei jedem Lauf ersetzt und enthält Dateigrößen nur für die gebauten Varianten.

| Name | Art | Zweck | Erwartete Wirkung |
|---|---|---|---|
| `original` | – | Das Spiel unverändert (Stand `walk-00`) | Große .emap-Karte (60 x 60), Musik, Schritte, `MOVE_DELAY 8` (7,5 Schritte/s) |
| `ascii-karte` | defs | Kapitel 2: Karte aus einer Textdatei | `walk_karte.txt` (60 x 36) und `entities_ascii.txt`. Karte und Entities im Browser editierbar |
| `k1-schnell` | defs `-DMOVE_DELAY=3` | Kapitel 1: eine Zahl ändert das Tempo | Figur läuft mehr als doppelt so schnell (20 Schritte/s) |
| `k1-stumm` | patch | Kapitel 1: ohne `audio_update()` | Musik ist **völlig stumm**, Soundeffekte (Schritte, Hiebe) bleiben hörbar |
| `k2-wasser` | patch + defs | Kapitel 2: ein `case` in `map_is_solid` | Auf der Textkarte lässt sich durch Wasser laufen |
| `k4-geist` | patch | Kapitel 4: Node bleibt in der Liste | `delete_from_list` und `free_entity` sind auskommentiert; besiegte Gegner bleiben als graue Geister, ihr Node bleibt in der L-Ansicht (Patch ca. 75 Zeilen, siehe unten) |
| `k5-leben` | ref `walk-05` | Kapitel 5 und Werkstatt: das Ergebnis des Kampf-Umbaus | Spieler hat 3 Leben, Kontakt kostet eins (Unverwundbarkeit mit Blinken, Rückstoß), HUD `Leben: N`, Game Over bei 0; Gegner sterben nur durch den Schwerthieb |

Bearbeitbar im Browser (`varianten.json`, Feld `dateien`):

- emap-Varianten: `full-fancy/data/entities.txt` (die `.emap`-Karte ist nicht von Hand editierbar)
- Textkarten-Varianten: `assets/maps/walk_karte.txt` und `full-fancy/data/entities_ascii.txt`

## k4-geist: was die Seite zeigen soll

`k4-geist.patch` baut die Variante und ist mit ca. 75 Zeilen Diff für Studierende zu lang. Er enthält neben den
auskommentierten Zeilen auch Schutzcode, damit der Geist stabil bleibt (`hp > 0`-Prüfungen in `update_enemies`,
`check_player_collision` und `player_attack`, dazu ein grauer Farbton in `draw_entity`). Der Schutzcode ist nicht das Lernziel.

- **Im Kapitel zeigen:** `k4-geist-kern.patch` (`wt-diff variante="k4-geist-kern"`). Das sind nur die zwei Stellen mit
  `delete_from_list` und `free_entity` im Zweig "Gegner besiegt" (`check_player_collision` und `player_attack`, Marker `enemy-killed`).
- **Im Browser spielen:** die Variante `k4-geist` (nicht der Kern-Patch). Der Kern-Patch allein baut zwar, ist aber ein
  Fehlerbild und kein stabiler Geist: Der Gegner bleibt in der Liste und in der Welt, die Berührung zählt in jedem Bild
  erneut als Sieg. Gemessen (Prüfung unten, 6 s): Kill-Zähler 333 und mehr, Dauerexplosion (über 1600 Partikel-Nodes), "game->entities: 1 Nodes".
  Das ist ein eindrucksvolles Beispiel dafür, dass `delete_from_list` mehr tut als Speicher aufzuräumen. Als Clip geeignet.
- Die Pflege-Regel: Ändert sich der `enemy-killed`-Abschnitt, müssen beide Patches nachgezogen werden (`walkthrough/check.sh` prüft, dass beide anwendbar sind und bauen).

### Reproduzierbare Prüfung (Browser)

Die Zufallsbewegung (`wander`) macht Gegner unzuverlässig. Deshalb ein Gegner mit `chase` und ein festes Schwert:

1. `tools/web/build-all.sh --out /tmp/wt --only original,k4-geist` (oder `make web`), dann `python3 -m http.server -d /tmp/wt`.
2. `shell-test.html?v=k4-geist&datei=full-fancy/data/entities.txt&text=<Inhalt von k4-geist-test-entities.txt, URL-kodiert>` öffnen, "Klicken zum Spielen".
3. Einmal `Pfeil links` antippen (Schwert holen), 6 Sekunden warten. Der Gegner läuft auf die Figur zu und wird besiegt.
4. **Erwartung `k4-geist`:** HUD zeigt `x 1`, unter der Figur steht ein grauer Gegner. Taste `L` (kurz gedrückt halten, ca. 150 ms): "game->entities: 1 Nodes".
5. **Erwartung `original`** (gleiche URL mit `v=original`): `x 1`, kein Gegner mehr, "game->entities: 0 Nodes".

Geprüft am Stand dieses Commits (Chromium, Playwright).
