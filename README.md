# Retro RPG Framework

Ein didaktisches Spiel-Framework für eine Vorlesung zu C-Datenstrukturen.

## Übersicht

Dieses Framework implementiert ein Top-Down-Adventure im Retro-Stil mit zwei Frontends:
- **ASCII-Terminal** - für CS50 Codespace (keine zusätzlichen Dependencies)
- **raylib** - für macOS/Linux mit Grafik-Sprites

## Projektstruktur

```
retrorpg/
├── simple/           # Didaktische Version für Vorlesung
│   ├── shared/       # Gemeinsamer Code
│   ├── live/         # Leere Stubs für Live-Coding
│   └── ref/          # Referenz-Implementierung
├── full/             # Feature-komplette Version (einfache Map)
├── full-fancy/       # Feature-komplette Version (Multi-Layer Map)
├── audio/            # Sound-Dateien
├── gfx/              # Grafiken und Sprites
└── assets/maps/      # Map-Dateien
```

## Kompilieren

```bash
# Hilfe anzeigen
make help
```

### Simple Version (für Vorlesung)

```bash
make simple-ascii-live    # ASCII mit leeren Stubs (vor Live-Coding)
make simple-ascii-ref     # ASCII mit Referenz-Implementierung
make simple-raylib-live   # raylib mit leeren Stubs
make simple-raylib-ref    # raylib mit Referenz-Implementierung
```

### Full Version (alle Features)

Voraussetzung für raylib:
- **macOS:** `brew install raylib`
- **Linux** (Ubuntu, Debian, Linux Mint, Fedora, WSL): `bash tools/install-raylib-linux.sh` (installiert clang und baut raylib aus den Quellen; `libraylib-dev` gibt es nicht in jeder Version)

```bash
make full                 # raylib mit Quest-System, Dialogen, Enemy-AI
make full-fancy           # wie full, aber mit Multi-Layer Map
```

## Walkthrough und Web-Build

Zum interaktiven Walkthrough (Webseite im Website-Repo, freiwillig) gehören in diesem Repo:

- **Web-Build** (WebAssembly, emscripten + raylib PLATFORM_WEB): `make web`, `make web-assets`, `make serve`
  in `full-fancy/`; alle Varianten auf einmal: `tools/web/build-all.sh` (mit `--install <Ordner>` in die Webseite).
  Voraussetzungen und Befunde: `walkthrough/BEFUNDE.md`. Der Spielcode bleibt gleich, Browser-Besonderheiten
  stehen nur in `#ifdef PLATFORM_WEB` (außerhalb der Marker).
- **Varianten** (`walkthrough/varianten/`): Compiler-Flags und Patches für die Browser-Experimente.
- **Checkpoints**: Tags `walk-00` bis `walk-04` (`walkthrough/tags.sh`; Kapitel 0 hat keinen Tag, nur `walkthrough/kap0/loesung.patch`), Aufgaben und Lösungen unter `walkthrough/kapN/`,
  Beschreibung in `walkthrough/README.md`. `walkthrough/check.sh` baut alles durch.
- **Marker** `/* WALK-BEGIN: name */ ... /* WALK-END: name */` im Quellcode liefern die Code-Ausschnitte der Webseite.
  **Marker nicht verschieben oder umbenennen, ohne die Webseite anzupassen** (Liste: `walkthrough/MARKER.md`,
  Prüfung: `walkthrough/check-markers.py`).
- Nativ gibt es zusätzlich `make raylib KARTE=ascii` (kleine Textkarte `assets/maps/walk_karte.txt`) und
  `make raylib EXTRA_DEFS=-DMOVE_DELAY=4`.
- `tools/install-raylib-linux.sh` baut raylib aus den Quellen (Ubuntu 26.04 hat kein `libraylib-dev`).

## Steuerung

| Taste | Aktion |
|-------|--------|
| WASD / Pfeiltasten | Bewegen |
| E / Enter | Interagieren (NPC ansprechen, Item aufheben) |
| Q / ESC | Beenden |
| R | Neustarten (bei Game Over) |

## Didaktisches Konzept

### Simple Version
1. **Live-Coding:** `entity.c` und `list.c` in `simple/live/` implementieren
2. Studierende sehen sofort das Ergebnis im Spiel
3. Referenz-Implementierung in `simple/ref/` zum Vergleich

### Full Version
- Zeigt was mit dem Framework möglich ist
- Quest-System mit NPC-Dialogen
- Gegner mit einfacher KI
- Victory/Game-Over Screens

## Lizenz

Für Lehrzwecke erstellt.
