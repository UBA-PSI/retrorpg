# Walkthrough zu RetroRPG: Checkpoints am eigenen Rechner

Dieser Ordner gehört zum interaktiven Walkthrough (freiwillig, zur Inspiration für eigene Spiele). Er
enthält die Aufgaben und Musterlösungen zu den Kapiteln. Sie können jede Aufgabe an Ihrem Rechner
nachbauen. Der Walkthrough funktioniert auch ohne.

## Die Tags

Jeder Tag ist ein Stand des Spiels:

| Tag | Stand |
|---|---|
| `walk-00` | Startstand (so spielt der Walkthrough im Browser) |
| `walk-01` | nach Kapitel 1: `MOVE_DELAY 6` und `printf` der Position |
| `walk-02` | nach Kapitel 2: eigene Insel in `walk_karte.txt`, anderer Busch für `TILE_TREE` |
| `walk-03` | nach Kapitel 3: `int steps` im `Player`, Anzeige im HUD |
| `walk-04` | nach Kapitel 4: `count_enemies()`, Anzeige im HUD |

Kapitel 0 hat **keinen** Tag (siehe unten).

Kapitel 0 hat keinen Tag: Dort ändern Sie nur `full-fancy/data/entities.txt`
(`walkthrough/kap0/loesung.patch`).

## Benutzen

```bash
git checkout walk-01              # in einen Stand wechseln (Ausgangspunkt für Kapitel 2)
git diff walk-01 walk-02          # Musterlösung von Kapitel 2 ansehen
git checkout walk-00 -- .         # Dateien auf den Startstand zurücksetzen (eigene Änderungen gehen verloren!)
```

Bauen und starten (Mac mit `brew install raylib`; unter Linux, also Ubuntu, Debian, Linux Mint, Fedora oder WSL, einmalig
`bash tools/install-raylib-linux.sh`):

```bash
cd full-fancy
make raylib                        # große Karte
make raylib KARTE=ascii            # kleine Textkarte (Kapitel 2)
./game_fancy
```

Im Kurs-Container gibt es kein raylib im Image: `tools/install-raylib-linux.sh` baut es aus den
Quellen. Das Fenster erscheint über noVNC, **ohne Ton**. Für Ton gibt es im Container noch keinen fertigen Weg:
`tools/web/build-all.sh --out full-fancy/web-dist` (braucht emscripten, siehe `BEFUNDE.md`), dann `make serve` in
`full-fancy/` und im Browser des eigenen Rechners über den weitergeleiteten Port 8080 die interne Testseite
`http://localhost:8080/shell-test.html?v=original` öffnen. Das ist ungetestet; `make web && make serve` allein zeigt nur eine
Verzeichnisliste, weil keine `index.html` dabei ist.

## Aufgaben je Kapitel

`walkthrough/kapN/aufgabe.md` beschreibt die Aufgabe, `loesung.patch` die Musterlösung (steckt im Tag
`walk-0N`), `zusatz.patch` eine freiwillige Zusatzaufgabe (nicht im Tag):

```bash
git checkout walk-01
git apply walkthrough/kap1/zusatz.patch
```

## Ideen für spätere Kapitel

Der Code ist an einigen Stellen absichtlich noch nicht „fertig“: Dort entstehen Übungen.

- **Kampf (Kapitel 6):** Heute besiegt schon die Berührung mit Schwert einen Gegner sofort
  (`check_player_collision`, Zweig `ENTITY_ENEMY`, ignoriert `hp`). Übung: so umbauen, dass nur
  der Schwerthieb (`player_attack`) einen Lebenspunkt abzieht. Bis dahin nicht „reparieren“.
- **`free_list` mit Funktionspointer:** `free_list(&liste, free_entity)` statt der dreifachen
  Aufräumschleife (Entities, Partikel, Inventar).
- **Duplikate zusammenführen:** `find_entity_at` (statt `is_npc_at` und der Suchschleifen in
  `game.c`/`render_raylib.c`) und `facing_to_delta` (statt vier gleicher `switch`).
- **Inventar als eigenes Modul** `inventory.c`/`inventory.h` (heute in `dialog.c`/`dialog.h`).
- **Quest-Kette aus Daten** statt aus `quest.c` (Kapitel 5).
- **`get_input` schließt den Dialog:** Das Frontend ändert Spielzustand. Gehört in `game_update`.
- **`particles_update`:** Löschen mit `prev`-Zeiger statt `delete_from_list` (sucht jedes Mal von vorn).
- **Loader robust machen:** Ein Tippfehler (`Enemy` statt `ENEMY`) wird heute stumm zum NPC;
  Kartenzeilen über 256 Zeichen zerfallen bei `fgets` in mehrere Zeilen.

## Weitere Dateien

- `varianten/`: Web-Varianten des Spiels (siehe `varianten.md`)
- `MARKER.md`: Marker im Quellcode, aus denen die Webseite Code-Ausschnitte zieht
- `BEFUNDE.md`: Technische Befunde zum Web-Build (für Betreuende)
- `tags.sh`, `check.sh`, `check-markers.py`: Werkzeuge für Betreuende (Tags erzeugen, alles prüfen)
