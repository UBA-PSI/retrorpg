# Marker für Code-Ausschnitte

Die Walkthrough-Webseite zieht ihre Code-Ausschnitte aus dem Quellcode. Dafür stehen im Code Zeilen der Form

```c
/* WALK-BEGIN: name */
...
/* WALK-END: name */
```

Regeln:

- Namen: Kleinbuchstaben, Ziffern, Bindestriche. Jeder Marker kommt **genau einmal pro Datei** vor.
- Marker ändern nichts am Verhalten (es sind Kommentare). Sie kreuzen keine `#if`-Grenzen und
  stehen nie in einem `#ifdef PLATFORM_WEB`.
- Marker dürfen sich verschachteln (z. B. `step-sound` in `get-input-move`). Die Webseite sollte die
  Marker-Zeilen im Ausschnitt weglassen.
- **Nicht verschieben oder umbenennen, ohne die Webseite anzupassen.** `walkthrough/check-markers.py`
  prüft die Liste (Teil von `walkthrough/check.sh`).
- **Erklärkommentare** (Zeilen mit „Neu:“) stehen teils innerhalb der Marker. Eine zusätzliche Zeile im Marker verschiebt die
  `fokus=`/`zu=`-Nummern der Webseite; deshalb Kommentare lieber in bestehenden Zeilen erweitern oder ans Zeilenende hängen.
  Absolute Zeilenangaben (`zeilen=`) stehen auf der Webseite für player.c, list.h und entities.txt.

Das Startgerüst für Kapitel 5 liegt unter `walkthrough/starter/` (nicht unter `full-fancy/src/`); `stufe2.c` hat die Marker `zustand`
(`typedef enum` und `naechster_zustand()`), `kollision` (Münze und Gegner mit `CheckCollisionRecs`) und `timer` (`verletzt_timer` herunterzählen).

Der Ausschnitt ist der Text *zwischen* den beiden Marker-Zeilen.

| Datei (`full-fancy/src/`) | Marker | Inhalt |
|---|---|---|
| main_raylib.c | `main-init` | `Game game;` bis `render_init();` |
| main_raylib.c | `game-loop` | `while (game.running) { ... }` |
| game.h | `input-struct` | `typedef struct { ... } Input;` |
| game.h | `game-struct` | `typedef struct { ... } Game;` |
| game.h | `render-interface` | die vier Prototypen `render_init`, `render_frame`, `render_cleanup`, `get_input` samt Doku-Kommentaren |
| game.c | `map-path` | `#ifndef MAP_PATH ... #endif` und `ENTITIES_PATH` |
| game.c | `game-init-load` | `map_load` bis `load_entities` in `game_init` |
| game.c | `game-update-move` | ab `int dx = 0, dy = 0;` der ganze Bewegungsblock (`if (dx != 0 \|\| dy != 0) { ... }`) |
| game.c | `game-cleanup` | `game_cleanup()`: gibt Figuren, Partikel, Inventar und Karten-Speicher frei (wird auch vom Neustart benutzt) |
| game.c | `is-npc-at` | *zusätzlich:* `is_npc_at()`, die einfachste Listen-Schleife (`while`, Cast von `curr->data`) |
| map.h | `tiletype-enum` | Erklärkommentar zu `enum` und `typedef enum { ... } TileType;` |
| map.h | `map-struct` | `typedef struct { ... } Map;` (ganzes Struct, auch die .emap-Felder) |
| map.c | `char-to-tile` | das `switch (c)` |
| map.c | `map-load-ascii` | die `fgets`-Schleife, die `tiles[row][col]` füllt |
| map.c | `map-is-solid` | der ASCII-Teil von `map_is_solid` (`TileType tile = ...` bis zum Ende des `switch`) |
| player.h | `player-struct` | `typedef struct { ... } Player;` |
| player.c | `player-move` | `player_move()` |
| audio.h | `audio-api` | die öffentlichen Funktionen samt Doku-Kommentaren |
| audio.c | `audio-update` | `audio_update()` |
| audio.c | `play-sfx` | `audio_play_sfx()` mit der `strcmp`-Kette und `printf("Audio: Unbekannter SFX ...")` |
| audio.c | `play-music` | der Lade-Teil von `audio_play_music()`: `printf("Lade Musik")`, `LoadMusicStream`, `PlayMusicStream`, `music_loaded = true;` |
| entity.h | `behavior-typedef` | `typedef struct Entity Entity;` und `typedef void (*Behavior)(...)` |
| entity.h | `entity-struct` | `struct Entity { ... };` |
| entity.c | `create-entity` | `create_entity()` |
| entity.c | `free-entity` | `free_entity()` |
| entity_loader.c | `load-loop` | die `while (fgets(...))`-Schleife komplett |
| entity_loader.c | `parse-line` | Variablen, `sscanf(...)` und die Zeile `if (parsed >= 4)` |
| list.h | `node-struct` | `typedef struct Node { ... } Node;` |
| list.c | `add-to-list` | `add_to_list()` |
| list.c | `delete-from-list` | `delete_from_list()` |
| list.c | `free-list` | `free_list()` |
| interaction.c | `pickup` | `case ENTITY_ITEM:` bis `break;` (Schwert, `audio_play_sfx("pickup")`, `delete_from_list`, `free_entity`) |
| interaction.c | `enemy-contact` | Kapitel 5: `case ENTITY_ENEMY:` bis `break;` in `check_player_collision` (Kontakt mit einem Gegner) |
| interaction.c | `enemy-killed` | in `player_attack`: der Block `if (e->hp <= 0) { ... delete_from_list ... free_entity }` |
| enemy_ai.c | `behavior-table` | `BehaviorEntry` und `behavior_table[]` |
| render_raylib.c | `move-delay` | `#ifndef MOVE_DELAY ... #endif` |
| render_raylib.c | `get-input-move` | Cooldown, die vier `IsKeyDown`-Zweige und der Schritt-Sound-Block |
| render_raylib.c | `step-sound` | nur der Block `if (moved) { ... }` (enthält `audio_play_sfx("step")`) |
| render_raylib.c | `init-window` | `SetConfigFlags`, `InitWindow`, `SetTargetFPS(60)`, `load_all_sprites()`, `audio_init()`, `audio_play_music("overworld")` |
| render_raylib.c | `render-frame-audio` | `void render_frame(Game *game)`, `{` und der Aufruf `audio_update();` mit Kommentar |
| render_raylib.c | `render-order` | von `/* 1. Map rendern */` bis `draw_player(...)`: Karte, Figuren, Spieler |
| render_raylib.c | `draw-map-loop` | die verschachtelte Schleife über die sichtbaren Kacheln (ASCII-Karten) |
| render_raylib.c | `draw-entities-loop` | die Schleife, die alle Entities zeichnet (`while`, nicht `for`) |
| render_raylib.c | `draw-tile` | `draw_tile()` bis einschließlich `case TILE_TREE` (endet mitten im `switch`!) |
| render_raylib.c | `char-sprite-rect` | `get_char_sprite_rect()` |
| render_raylib.c | `hud` | die Statusleiste unten (Schwert-Icon, Inventar, Kill-Zähler) |
| render_raylib.c | `count-nodes` | *zusätzlich:* `count_nodes()`, eine `for`-Schleife über die Liste (Listen-Overlay) |

## Abweichungen von der Planungstabelle

- **`draw-entities-loop`**: Die in der Planung genannte `for`-Schleife (`render_raylib.c:262`) gehört zu
  `update_shake()` (Wackeln beim Treffer), nicht zum Zeichnen. Gezeichnet wird in einer `while`-Schleife
  in `render_frame`; die ist markiert. Die `for`-Variante steht in `count-nodes`.
- **`game-update-move`**: bewusst der ganze Block bis zur schließenden Klammer des `if (dx != 0 || ...)`
  (statt nur bis `player_move`), damit er balanciert ist. Er enthält auch das `particles_dust`-Stück, in dem
  Kapitel 1 das `printf` einfügt.
- **`draw-tile`** endet nach `case TILE_TREE`; der Ausschnitt ist deshalb nicht balanciert.
- **`map-struct`**: das ganze Struct (die ASCII-Felder liegen am Anfang, die `.emap`-Felder danach; mit
  `zu=` einklappbar).
- **`play-music`**: nur der Lade-Teil; die `strcmp`-Kette zur Pfadwahl steht außerhalb (`audio.c` baut den
  Pfad aus Makros, weil der Web-Build andere Dateinamen hat).
- **`hud`** ist der Inhalt des `else`-Zweigs der Statusleiste (ohne Game-Over- und Sieg-Anzeigen).
- **Verschachtelung**: `step-sound` in `get-input-move`; `draw-map-loop` und `draw-entities-loop` in `render-order`.
- **Zusätzliche Marker**: `is-npc-at`, `count-nodes` (einfache Listen-Durchläufe für Kapitel 4).
