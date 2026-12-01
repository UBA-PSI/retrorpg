# Befunde zum Web-Build (Stand der Prüfung: 2026-11-30)

Technische Notizen für Betreuende und für die Webseite. Alles hier wurde gebaut und im Browser geprüft
(Chromium über Playwright, macOS), sofern nicht als "ungetestet" markiert.

## 1. Werkzeuge (außerhalb des Repos)

| Was | Version | Ort | Installation |
|---|---|---|---|
| emscripten (emsdk) | 7.0.1 | `~/.cache/emsdk` | `git clone https://github.com/emscripten-core/emsdk ~/.cache/emsdk && cd ~/.cache/emsdk && ./emsdk install latest && ./emsdk activate latest` |
| raylib für das Web | 6.2 (gleich wie `brew info raylib`) | `~/.cache/raylib-web/{lib,include}` | Quelle `git clone --depth 1 --branch 6.2 https://github.com/raysan5/raylib ~/.cache/raylib-src`; dann mit `source ~/.cache/emsdk/emsdk_env.sh`: `cd ~/.cache/raylib-src/src && make PLATFORM=PLATFORM_WEB -B`; `libraylib.web.a` als `~/.cache/raylib-web/lib/libraylib.a` und `raylib.h raymath.h rlgl.h` nach `~/.cache/raylib-web/include/` kopieren |
| oggenc (nur zum Erzeugen von `audio/web/`) | vorbis-tools 1.4.3 | brew | `brew install vorbis-tools` (das ffmpeg dieses Rechners hat keinen libvorbis-Encoder) |

Alle sieben Varianten zu bauen dauert etwa 15 Sekunden (`tools/web/build-all.sh`).

## 2. Größen

| Variante | wasm | js |
|---|---|---|
| `original` | 498 KB | 153 KB |
| `ascii-karte` | 498 KB | 153 KB |
| `k1-schnell` | 498 KB | 153 KB |
| `k1-stumm` | 490 KB | 153 KB |
| `k2-wasser` | 498 KB | 153 KB |
| `k4-geist` | 498 KB | 153 KB |

- `retrorpg-assets.data`: 3.32 MB, `retrorpg-assets.js`: 10.4 KB (einmal für alle Varianten).
- Komprimiert (gzip): wasm etwa 210 KB, js etwa 40 KB, assets.data etwa 3,1 MB (PNG und OGG sind schon komprimiert).
- Optimierungsstufe: `-O2` (der Plan nannte `-Os`); die Größe liegt auch so deutlich im Budget, deshalb nicht umgestellt.
- Budget war: wasm je ≤ 1 MB (erfüllt, ~0,5 MB), Assets ≤ 6 MB (erfüllt, 3,5 MB). Nichts davon lädt vor dem Klick auf "Klicken zum Spielen".
- `audio/web/`: 1,2 MB (Musik-Loop 763 KB, Siegesmusik 324 KB, Rest klein), siehe `audio/web/LIZENZEN.md`.

## 3. Inhalt des Pakets (`retrorpg-assets.data`, virtuelles Dateisystem unter `/retrorpg/`)

- `gfx/monogram.ttf`, `gfx/Pixel Health Pack/hearts.png`
- `gfx/Pipoya RPG Tileset 32x32/[Base]BaseChip_pipo.png` und `[A]_type1/[A]{Grass1,Water1,Dirt1,Flower}_pipo.png`
- `gfx/Pipoya RPG Tileset 32x32/SampleMap/{[A]WaterFall_pipo,[Base]BaseChip_pipo,[A]Grass_pipo,[A]Water_pipo,[A]Flower_pipo}.png` (die Tilesets der `.emap`-Karte)
- `gfx/PIPOYA FREE RPG Character Sprites NEKONIN/pipo-nekonin{001,003,005,007,009,015,016,020,021}.png`
- `assets/maps/samplemap.emap`, `assets/maps/walk_karte.txt`, `assets/maps/world_fancy.txt`
- `full-fancy/data/entities.txt`, `full-fancy/data/entities_ascii.txt`
- `audio/web/*` (OGG)

`monogram-bitmap.png/.json` werden vom Renderer nicht geladen.

## 4. Vertrag mit der Webseite (Shell)

- Mount `/retrorpg/`, Arbeitsverzeichnis `/retrorpg/full-fancy` (das Spiel lädt `../gfx/...`, `../assets/...`, `data/...`).
- Dateien: `retrorpg-assets.js/.data`, `retrorpg-<variante>.js/.wasm`. Globales `Module` mit `noInitialRun: true`
  (Build mit `-sINVOKE_RUN=0`), `canvas`, `print`, `printErr`, `locateFile`, `onRuntimeInitialized`.
  Reihenfolge: erst `retrorpg-assets.js`, dann `retrorpg-<v>.js`.
- Exportiert: `FS`, `callMain`, `ccall`, `HEAPF32` und die C-Funktion `_wt_set_audio` (`Module.ccall('wt_set_audio', null, ['number'], [1])`).
- In `onRuntimeInitialized`: `FS.chdir('/retrorpg/full-fancy')`, Überschreibungen per `FS.writeFile('/retrorpg/' + pfad, text)`, dann `Module.callMain([])`.
- **Globale Namen**: Die emscripten-Skripte legen globale Variablen wie `out`, `err`, `Module` an. Eigener Seitencode darf `out`/`err` nicht als `const`/`let` deklarieren (sonst: "Identifier 'out' has already been declared").
- **Tab-Falle**: GLFW ruft `preventDefault()` auf Tab, Pfeiltasten und Leertaste auf (geprüft). Pfeile und Leertaste
  sollen so bleiben (kein Scrollen der Seite). Tab muss die Shell abfangen, sonst kommt man mit der Tastatur nicht aus dem Spiel:
  `window.addEventListener('keydown', e => { if (e.key === 'Tab') e.stopImmediatePropagation(); }, true);`
  (Capture-Handler vor GLFW; geprüft: der Fokus wandert danach weiter. Siehe `tools/web/shell-test.html`).
- Escape, Q, F, M, L, Enter gelangen unbehandelt (`defaultPrevented === false`) zur Seite. Im Spiel selbst sind Q/Escape/F im Web ohne Wirkung (`#ifdef PLATFORM_WEB`), M und L funktionieren.
- Console: außer dem 404 für `favicon.ico` keine Fehler. Warnungen: `The ScriptProcessorNode is deprecated` (miniaudio, harmlos), raylib-Log `GL: NPOT textures extension not found` und `FONT: Updating atlas size to fit all characters` (harmlos).

## 5. Schleife: ASYNCIFY, nicht `emscripten_set_main_loop`

`main_raylib.c` bleibt unverändert (das `while (game.running)` ist genau das, was Kapitel 1 zeigt). Raylib ruft im Web in
`WindowShouldClose()` selbst `emscripten_sleep(12)` auf und gibt dem Browser dadurch die Kontrolle zurück; `SetTargetFPS(60)` hält das Tempo.

Gemessen (Chromium, Mac, 60-Hz-Bildschirm):

- Bilder pro Sekunde: **59,98** (gezählt über `bindFramebuffer(null)`).
- Schrittgeschwindigkeit: `MOVE_DELAY 8` → 15 Schritte in 2 s (**7,5 Schritte/s**, wie nativ); `MOVE_DELAY 6` → 20 Schritte in 2 s (10 pro Sekunde).
- Kein Ruckeln, kein Absturz. Der Rückfall (`#ifdef PLATFORM_WEB`-Block mit `emscripten_set_main_loop_arg(frame, &game, 60, 1)`) war nicht nötig.
- Noch nicht geprüft: Safari/Firefox, 120-Hz-Bildschirme (`SetTargetFPS(60)` und `MOVE_DELAY` zählen Frames, das Tempo sollte gleich bleiben).

## 6. Der "Font-Fehler" (`LoadFontEx(monogram.ttf, 96)` out of bounds)

Ursache: **zu kleiner Stack.** Emscriptens Standard-Stack ist 64 KB; `Game game;` in `main` allein ist rund 262 KB groß
(`Map` enthält `tiles[256][256]`), dazu kommen die Stack-Arrays von `stb_truetype` beim Laden des Fonts.
Gemessen (Variante `original`):

| Einstellung | Ergebnis |
|---|---|
| `-sSTACK_SIZE` fehlt (64 KB) | `memory access out of bounds` schon beim Start |
| `-sSTACK_SIZE=512KB` | läuft, Font lädt (95 Glyphen, Atlas 1024x1024) |
| `-sSTACK_SIZE=1MB` | läuft |
| ohne `-sALLOW_MEMORY_GROWTH=1` (Stack 4 MB) | `Aborted(OOM)` direkt nach dem Font (Texturen, Musik-Puffer, Atlas) |

Fix: `-sSTACK_SIZE=2MB` (Faktor 4 über dem gemessenen Minimum) und `-sALLOW_MEMORY_GROWTH=1`. Der Font bleibt unverändert, `FONT_SIZE 96` ist kein Problem.

## 7. Ton im Web

- **Start per Klick.** Browser lassen Ton erst nach einer Nutzergeste zu. Die Shell zeigt "Klicken zum Spielen" und startet das Spiel erst im Klick-Handler. Dann meldet `AudioContext.state` `running` (miniaudio, 48 kHz).
- **HEAPF32**: ohne `-sEXPORTED_RUNTIME_METHODS=...,HEAPF32` bricht der Ton ab. Mit Export läuft er.
- Gemessen mit einem `AnalyserNode` am Audioausgang: Variante `original` Musik Spitzenpegel 0,23; Ton aus (`wt_set_audio(0)`) 0,00; Ton an (`wt_set_audio(1)`) wieder 0,20.
- Dateien: nur `audio/web/*.ogg` (siehe `LIZENZEN.md`). Pfade stehen in `audio.c` in einem eigenen `#ifdef PLATFORM_WEB`-Block; der native Build ist unverändert (gleiche Dateinamen wie vorher, nur über Makros). Im Web spielt "battle" denselben Loop wie "overworld" (wird im Spiel nie angefordert), "victory" eine 32-Sekunden-Schleife.
- **Ohne `UpdateMusicStream` (Variante `k1-stumm`): vollständige Stille für die Musik.** Erklärung aus raylib 6.2 (`raudio.c`):
  Ein Musik-Strom ist ein Puffer aus zwei Hälften. Beide gelten anfangs als "verarbeitet". Der Mixer liest nur Hälften, die *nicht*
  als verarbeitet markiert sind, und füllt den Rest mit Nullen. Befüllt werden die Hälften ausschließlich in `UpdateMusicStream`
  (aus dem Spiel: `audio_update()`, jedes Bild). Ohne diesen Aufruf wird nie ein Sample abgelegt. Es gibt also weder einen kurzen
  wiederholten Ausschnitt noch Stottern, sondern Stille. Gemessen: Musik-Spitzenpegel **0,00**, Schritt-Sounds (statische `Sound`, brauchen kein Update) weiter hörbar (Pegel 0,14).
  Für Kapitel 1: "Der Musik-Strom braucht in jedem Bild einen Anstoß, Soundeffekte nicht."

## 8. Weitere Befunde

- **ASCII-Karte**: Auf `world_fancy.txt` (80x48, fast ganz Sandweg `,`) sah das Spiel schwach aus (alles beige), außerdem zeigten `TILE_TREE`, `TILE_BUSH` und
  `TILE_ROCK` Farbflächen aus Zeile 0 des Tilesets statt Sprites. Deshalb: neue Karte `assets/maps/walk_karte.txt` (60x36, Gras, Weg, See mit Brücke, Teich,
  Wald, Büsche, Felsen, Blumen, Garten) und `full-fancy/data/entities_ascii.txt` (4 NPCs, Schwert zwei Schritte links vom Start, 6 Gegner), außerdem
  korrigierte Ausschnitte in `draw_tile` (Busch (0,160), dunkler Busch (32,160), Fels (0,256)). Die große `.emap`-Karte ist davon nicht betroffen.
- **Nachgebessert nach dem Review** (alle in `draw_tile`, im Browser mit der Variante `ascii-karte` geprüft): `TILE_BRIDGE` zeigte Blätter mit schwarzen Dreiecken
  (Rechteck (64, 96)); jetzt Holzplanken mit senkrechter Maserung `(0, 896)` im Base-Tileset (Planken quer zu einer West-Ost-Brücke). `TILE_FLOWER` zeigte die Ecke eines Autotile-Blocks (`[A]Flower_pipo.png`, (0, 128)) mit schwarzem Rand;
  jetzt Gras plus die rosa Blume `(160, 192)` aus dem Base-Tileset. `poster-ascii-karte.jpg` ist neu erzeugt.
- `world_fancy.txt` hatte 16 Zeilen mit 79 statt 80 Zeichen (die rechte Randwand sprang nach links); auf 80 Zeichen korrigiert (eigener Commit).
- `FLAG_WINDOW_RESIZABLE` würde die Canvas-Größe im Web auf die Fenstergröße setzen (raylib-Resize-Callback). Im Web wird das Flag nach `InitWindow` gelöscht und die Größe fest auf 1200x864 gesetzt; die Seite skaliert per CSS.
- Die Dateigröße der `.js`-Dateien (153 KB je Variante) steckt fast ganz im emscripten-Laufzeitcode und ist je Variante gleich.
- `k4-geist`: Der Patch (75 Zeilen Diff, für die Seite zu lang; für `wt-diff` gibt es `k4-geist-kern.patch` mit nur den zwei auskommentierten Stellen, siehe `varianten/varianten.md`, dort auch die reproduzierbare Browser-Prüfung) lässt besiegte Gegner als graue Geister stehen (`hp <= 0`); Geister bewegen sich nicht, zählen nicht doppelt und werden von Hieben ignoriert. Ihre Nodes bleiben in der Taste-L-Kette.

## 9. Container (Linux, Kurs-Image)

`tools/install-raylib-linux.sh` baut raylib 6.2 aus den Quellen (X11/OpenGL/ALSA-Entwicklungspakete per apt, statische Bibliothek nach `/usr/local`, `raylib.pc`, `umask 022` vor `make install`).

- **Getestet** in `ubuntu:26.04` (arm64, Docker Desktop) als root mit `apt-get install clang`: Skript läuft durch, `pkg-config --modversion raylib` = 6.2, `make raylib` in `full-fancy/` baut das Spiel ohne Warnungen.
- **Startgerüst** (`walkthrough/starter/`): in Docker (arm64) auf Ubuntu 22.04 und 24.04, Debian 13, Fedora 43 und im Kurs-Image gebaut (`EXTRA=-Werror`, auch `make debug`) und unter Xvfb gestartet (alle drei Stufen laufen, ohne Soundkarte nur ALSA-Meldungen). Ubuntu 24.04 und Debian 13 liefern die AddressSanitizer-Laufzeit nicht mit `clang` aus; `tools/install-raylib-linux.sh` installiert dafür `libclang-rt-dev`.
- **Ungetestet**: im echten Image `ghcr.io/inf-zone/codespace` (x86_64, Benutzer ohne root, `sudo`), Start des Fensters unter Xvfb/noVNC, Windows/WSL.
- noVNC überträgt keinen Ton. Ton im Container: `tools/web/build-all.sh --out full-fancy/web-dist`, dann `make serve` und im Browser des eigenen Rechners über den weitergeleiteten Port die Testseite `shell-test.html` öffnen (`make web && make serve` allein zeigt nur eine Verzeichnisliste, es fehlt eine `index.html`; setzt emscripten und eine Web-raylib im Image voraus, ungetestet; Vorschlag in `retrorpg-walkthrough/vorschlag-devcontainer-ton.md` im Materialrepo).


## 9a. Linux-Desktop (Ubuntu, Debian, Fedora)

`tools/install-raylib-linux.sh` installiert per apt (Ubuntu, Debian, Linux Mint, Pop!_OS, WSL) oder dnf (Fedora) clang,
git, pkg-config und die Entwicklungspakete für OpenGL, X11 und ALSA und baut dann raylib 6.2. `clang` gehört dazu, weil das
Makefile `CC = clang` setzt und `build-essential` nur gcc mitbringt. Fedora sucht `.pc`-Dateien nicht unter `/usr/local`;
das Skript legt dann einen Link nach `/usr/lib64/pkgconfig`.

- **Getestet** in Docker (arm64): `ubuntu:24.04`, `debian:13`, `fedora:43`: Skript läuft durch, `make raylib` baut ohne Warnung.
  In `ubuntu:24.04` mit `xvfb-run` gestartet: Fenster und OpenGL (Mesa) laufen, das Spiel lädt alle Texturen.
- **Ton** nativ: raylib (miniaudio) spricht ALSA, PulseAudio und PipeWire an; auf einem echten Desktop sollte es also klingen.
  Ungetestet, weil der Docker-Container keine Soundkarte hat.
- **Wayland** (Standard bei Ubuntu und Fedora): Das Fenster läuft über XWayland, ungetestet auf echter Hardware.

## 10. Tests, die gelaufen sind

- `walkthrough/check.sh` (alles grün): Marker je Tag; nativer Build und Web-Build je Tag ohne Warnungen; jede `zusatz.patch` baut; `kap0` und alle Varianten-Patches wenden an und bauen; `git diff walk-00 walk-04` enthält nur erwartete Dateien.
- Browser (Playwright, `tools/web/shell-test.html`): alle sechs Varianten starten, Canvas nicht schwarz, Pfeiltaste ändert das Bild, keine Konsolenfehler (außer Favicon-404); `entities.txt`-Override ändert "Entities geladen" von 11 auf 1; Kartenüberschreibung (`walk_karte.txt`) ändert "Map geladen: 60x36" auf 7x4; `ascii-karte` meldet "Map geladen: 60x36", "Startposition: (6, 15)".
- `k4-geist` nach dem Review (Playwright, `chase`-Gegner mit festem Schwert, `varianten/k4-geist-test-entities.txt`): HUD `x 1`, grauer Geist, L-Ansicht `game->entities: 1 Nodes`; dieselbe Prüfung mit `original`: `0 Nodes`. Der Kern-Patch allein: Kill-Zähler läuft in 6 s auf über 300.
- Kapitel 0 nach dem Review: Gegner `ENEMY 37 30 slime wander` (7 Kacheln vom Start, `wander`), 8 s ohne Eingabe kein Game Over.
- Der gemeinsame Playwright-Browser wurde während der Tests von anderen Sitzungen mitbenutzt; die Tests laufen deshalb in eigenen Tabs.

## 11. Offene Punkte

- **Schritte-Sounds sind CC BY 3.0 (Namensnennung nötig, nicht CC0)**: gehört in die Lizenz-Fußzeile der Spielseite (Website, Arbeitspaket F2).
- Lizenz "RPG Sound Pack" (artisticdude, CC0 laut Quelle) und Pipoya-Grafik: im Repo liegt keine Lizenzdatei; Schritte-Sounds sind CC BY 3.0 (Namensnennung), obwohl der Ordner "cc0" heißt.
- Tags und Zweig sind lokal. Veröffentlichen (`git push origin walkthrough walk-00 ... walk-04`) entscheidet der Dozent.
- Touch-Bedienung (Tastaturereignisse per `postMessage`) und Safari sind ungetestet.
