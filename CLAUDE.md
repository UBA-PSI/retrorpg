# CLAUDE.md (retrorpg)

Didaktisches Zelda-artiges Spiel-Framework für eine C-Vorlesung (Uni Bamberg). Hauptspiel: `full-fancy/`
(raylib). Varianten `simple/` und `full/` sind ältere Stände.

## Walkthrough und Web-Build

Zum interaktiven Walkthrough (Webseite im Website-Repo, freiwillig) gehören in diesem Repo:

- **Web-Build** (WebAssembly, emscripten + raylib PLATFORM_WEB): `make web`, `make web-assets`, `make serve`
  in `full-fancy/`; alle Varianten auf einmal: `tools/web/build-all.sh` (mit `--install <Ordner>` in die Webseite).
  Voraussetzungen und Befunde: `walkthrough/BEFUNDE.md`. Der Spielcode bleibt gleich, Browser-Besonderheiten
  stehen nur in `#ifdef PLATFORM_WEB` (außerhalb der Marker).
- **Varianten** (`walkthrough/varianten/`): Compiler-Flags und Patches für die Browser-Experimente.
- **Checkpoints**: Tags `walk-00` bis `walk-05` (`walkthrough/tags.sh`), Aufgaben und Lösungen unter `walkthrough/kapN/`,
  Beschreibung in `walkthrough/README.md`. `walkthrough/check.sh` baut alles durch (Tags, Startgerüst, Werkstatt).
- **Kapitel 5** (eigenes Spiel): `walk-05` ist der Kampf-Umbau (Spieler hat `hp` und `hurt_timer`, Gegner stirbt nur im Schwerthieb).
  `walkthrough/starter/` ist das Startgerüst (`stufe1.c` bis `stufe3.c`, `make stufe1`, Marker in `stufe2.c`),
  `walkthrough/werkstatt/` sind Aufgabenkarten als Patches gegen `walk-05`.
- **Marker** `/* WALK-BEGIN: name */ ... /* WALK-END: name */` im Quellcode liefern die Code-Ausschnitte der Webseite.
  **Marker nicht verschieben oder umbenennen, ohne die Webseite anzupassen** (Liste: `walkthrough/MARKER.md`,
  Prüfung: `walkthrough/check-markers.py`).
- Nativ gibt es zusätzlich `make raylib KARTE=ascii` (kleine Textkarte `assets/maps/walk_karte.txt`) und
  `make raylib EXTRA_DEFS=-DMOVE_DELAY=4`.
- `tools/install-raylib-linux.sh` installiert clang und die Entwicklungspakete (apt oder dnf) und baut raylib aus den Quellen
  (Ubuntu 26.04 hat kein `libraylib-dev`). Getestet in Docker (arm64): Ubuntu 22.04 und 24.04, Debian 13, Fedora 43, Kurs-Image; dort bauen auch `walkthrough/starter/` und `make debug`
  (AddressSanitizer braucht auf Ubuntu 24.04 und Debian 13 `libclang-rt-dev`, das Skript installiert es mit).

## Bauen (nativ, macOS)

```bash
cd full-fancy && make raylib && ./game_fancy      # raylib per brew
```

## Konventionen

- Code-Kommentare und Texte auf Deutsch, Studierende werden gesiezt.
- Die Aufgaben und Texte unter `walkthrough/` sind freiwillig und "zur Inspiration" (nie "Prüfungsstoff").
- Nicht pushen oder taggen ohne Rückfrage; `walk-*`-Tags entstehen nur über `walkthrough/tags.sh`.
