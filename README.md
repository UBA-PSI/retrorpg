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
- **Linux:** `apt install libraylib-dev`

```bash
make full                 # raylib mit Quest-System, Dialogen, Enemy-AI
make full-fancy           # wie full, aber mit Multi-Layer Map
```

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
