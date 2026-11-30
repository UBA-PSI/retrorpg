# ============================================================================
# Makefile fuer Retro RPG Framework - Full-Fancy Version
# ============================================================================
#
# Diese Version nutzt die samplemap.emap mit Multi-Layer Rendering:
# - Quest-System mit NPC-Dialogen
# - Enemy-AI (bewegende Gegner)
# - Extended Map Support (.emap) mit echten Tileset-Sprites
# - Multi-Layer Rendering (Ground, Objects, Decorations)
# - Autotiling
# - Victory-Screen
#
# Build-Target:
#   make raylib   - raylib-Version (Standard)
#   make clean    - Aufraeumen
#
# ============================================================================

# Compiler
CC = clang
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g

# raylib-Konfiguration
RAYLIB_CFLAGS = $(shell pkg-config --cflags raylib 2>/dev/null || echo "-I/opt/homebrew/include")
RAYLIB_LIBS = $(shell pkg-config --libs raylib 2>/dev/null || echo "-L/opt/homebrew/lib -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreAudio -framework CoreVideo")

# Quelldateien
SRC = src/game.c src/map.c src/player.c src/audio.c \
      src/entity.c src/list.c src/entity_loader.c src/interaction.c \
      src/dialog.c src/quest.c src/enemy_ai.c src/particle.c \
      src/main_raylib.c src/render_raylib.c

# Include-Pfad
INCLUDES = -Isrc

# Ausgabe-Verzeichnis
OUTDIR = .

# Zusaetzliche -D-Flags fuer den nativen Build, z.B.
#   make raylib EXTRA_DEFS=-DMOVE_DELAY=4
EXTRA_DEFS ?=

# make raylib KARTE=ascii  -> ASCII-Karte (walk_karte.txt) statt der .emap-Karte
ifeq ($(KARTE),ascii)
KARTE_DEFS = -DMAP_PATH='"../assets/maps/walk_karte.txt"' -DENTITIES_PATH='"data/entities_ascii.txt"'
endif

# --- Web-Build (emscripten), siehe walkthrough/BEFUNDE.md ---
EMSDK       ?= $(HOME)/.cache/emsdk
RAYLIB_WEB  ?= $(HOME)/.cache/raylib-web
WEBOUT      ?= web-dist
VARIANTE    ?= original
WEB_DEFS    ?=
EMCC        ?= $(EMSDK)/upstream/emscripten/emcc
FILE_PACKAGER ?= $(EMSDK)/upstream/emscripten/tools/file_packager
REPO_ROOT   := $(abspath ..)
WEBOUT_ABS  = $(abspath $(WEBOUT))
WEB_CFLAGS  = -std=c11 -Wall -Wextra -pedantic -O2

# ============================================================================
# BUILD TARGETS
# ============================================================================

.PHONY: all raylib clean help web web-assets serve

all: raylib

# --- raylib Version (einziges Target) ---

raylib: $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(RAYLIB_CFLAGS) -DUSE_RAYLIB_AUDIO $(KARTE_DEFS) $(EXTRA_DEFS) -o $(OUTDIR)/game_fancy $^ $(RAYLIB_LIBS)
	@echo ""
	@echo "=== Full-Fancy Version gebaut ==="
	@echo "Starte mit: ./game_fancy"
	@echo ""

# --- Web-Version (WebAssembly) ---
#
# make web VARIANTE=original [WEB_DEFS=-DMOVE_DELAY=3]   -> $(WEBOUT)/retrorpg-<variante>.{js,wasm}
# make web-assets                                        -> $(WEBOUT)/retrorpg-assets.{js,data}
# make serve                                             -> http://localhost:8080/
#
# Voraussetzung: emsdk (EMSDK) und raylib fuer PLATFORM_WEB (RAYLIB_WEB), siehe
# walkthrough/BEFUNDE.md. Der Spielcode bleibt unveraendert; nur Browser-Besonderheiten
# stehen in #ifdef PLATFORM_WEB.
web: $(SRC) src/web_bridge.c
	mkdir -p $(WEBOUT)
	$(EMCC) $(WEB_CFLAGS) -DPLATFORM_WEB -DUSE_RAYLIB_AUDIO $(WEB_DEFS) $(INCLUDES) -I$(RAYLIB_WEB)/include \
	    $^ $(RAYLIB_WEB)/lib/libraylib.a \
	    -sUSE_GLFW=3 -sASYNCIFY -sSTACK_SIZE=2MB -sALLOW_MEMORY_GROWTH=1 \
	    -sINVOKE_RUN=0 -sFORCE_FILESYSTEM=1 \
	    -sEXPORTED_RUNTIME_METHODS=FS,callMain,ccall,HEAPF32 \
	    -sEXPORTED_FUNCTIONS=_main,_wt_set_audio \
	    -o $(WEBOUT)/retrorpg-$(VARIANTE).js
	@ls -la $(WEBOUT)/retrorpg-$(VARIANTE).*

# Assets einmal fuer alle Varianten: virtuelles Dateisystem /retrorpg/... (Spiel laeuft in /retrorpg/full-fancy)
web-assets:
	mkdir -p $(WEBOUT)
	rm -f $(WEBOUT)/retrorpg-assets.data $(WEBOUT)/retrorpg-assets.js
	@cd $(REPO_ROOT) && "$(FILE_PACKAGER)" "$(WEBOUT_ABS)/retrorpg-assets.data" \
	    --js-output="$(WEBOUT_ABS)/retrorpg-assets.js" \
	    --preload "gfx/monogram.ttf@/retrorpg/gfx/monogram.ttf" \
	    --preload "gfx/Pixel Health Pack/hearts.png@/retrorpg/gfx/Pixel Health Pack/hearts.png" \
	    --preload "gfx/Pipoya RPG Tileset 32x32/[Base]BaseChip_pipo.png@/retrorpg/gfx/Pipoya RPG Tileset 32x32/[Base]BaseChip_pipo.png" \
	    $(foreach f,Grass1 Water1 Dirt1 Flower,--preload "gfx/Pipoya RPG Tileset 32x32/[A]_type1/[A]$(f)_pipo.png@/retrorpg/gfx/Pipoya RPG Tileset 32x32/[A]_type1/[A]$(f)_pipo.png") \
	    $(foreach f,[A]WaterFall_pipo [Base]BaseChip_pipo [A]Grass_pipo [A]Water_pipo [A]Flower_pipo,--preload "gfx/Pipoya RPG Tileset 32x32/SampleMap/$(f).png@/retrorpg/gfx/Pipoya RPG Tileset 32x32/SampleMap/$(f).png") \
	    $(foreach n,001 003 005 007 009 015 016 020 021,--preload "gfx/PIPOYA FREE RPG Character Sprites NEKONIN/pipo-nekonin$(n).png@/retrorpg/gfx/PIPOYA FREE RPG Character Sprites NEKONIN/pipo-nekonin$(n).png") \
	    --preload "assets/maps/samplemap.emap@/retrorpg/assets/maps/samplemap.emap" \
	    --preload "assets/maps/walk_karte.txt@/retrorpg/assets/maps/walk_karte.txt" \
	    --preload "assets/maps/world_fancy.txt@/retrorpg/assets/maps/world_fancy.txt" \
	    --preload "full-fancy/data/entities.txt@/retrorpg/full-fancy/data/entities.txt" \
	    --preload "full-fancy/data/entities_ascii.txt@/retrorpg/full-fancy/data/entities_ascii.txt" \
	    --preload "audio/web@/retrorpg/audio/web"
	@ls -la $(WEBOUT)/retrorpg-assets.*

serve:
	@echo "Spiel im Browser: http://localhost:8080/ (Strg+C beendet den Server)"
	python3 -m http.server 8080 -d $(WEBOUT)

# --- Aufraeumen ---

clean:
	rm -f $(OUTDIR)/game_fancy
	rm -rf *.dSYM $(WEBOUT)
	@echo "Aufgeraeumt."

# ============================================================================
# HILFSTEXTE
# ============================================================================

help:
	@echo ""
	@echo "Retro RPG Framework - Full-Fancy Version"
	@echo "========================================="
	@echo ""
	@echo "Verfuegbare Targets:"
	@echo ""
	@echo "  raylib   - raylib-Version mit allen Features (Standard)"
	@echo "  web      - WebAssembly-Build (emscripten), siehe walkthrough/BEFUNDE.md"
	@echo "  web-assets - Spiel-Assets fuer den Web-Build packen"
	@echo "  serve    - web-dist/ unter http://localhost:8080/ ausliefern"
	@echo "  clean    - Kompilierte Dateien loeschen"
	@echo ""
	@echo "Features:"
	@echo "  - Quest-System mit NPC-Dialogen"
	@echo "  - Bewegende Gegner (Enemy-AI)"
	@echo "  - Extended Map (.emap) mit Multi-Layer Rendering"
	@echo "  - Echte Tileset-Sprites"
	@echo "  - Autotiling fuer Wasser"
	@echo "  - Victory-Screen bei Quest-Abschluss"
	@echo ""
	@echo "Beispiel:"
	@echo "  make raylib    # Baut die Full-Fancy-Version"
	@echo "  ./game_fancy   # Startet das Spiel"
	@echo ""
