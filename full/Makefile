# ============================================================================
# Makefile fuer Retro RPG Framework - Full Version
# ============================================================================
#
# Diese Version enthaelt alle Features:
# - Quest-System mit NPC-Dialogen
# - Enemy-AI (bewegende Gegner)
# - Extended Map Support (.emap)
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
      src/dialog.c src/quest.c src/enemy_ai.c \
      src/main_raylib.c src/render_raylib.c

# Include-Pfad
INCLUDES = -Isrc

# Ausgabe-Verzeichnis
OUTDIR = .

# ============================================================================
# BUILD TARGETS
# ============================================================================

.PHONY: all raylib clean help

all: raylib

# --- raylib Version (einziges Target) ---

raylib: $(SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(RAYLIB_CFLAGS) -DUSE_RAYLIB_AUDIO -o $(OUTDIR)/game_full $^ $(RAYLIB_LIBS)
	@echo ""
	@echo "=== Full Version gebaut ==="
	@echo "Starte mit: ./game_full"
	@echo ""

# --- Aufraeumen ---

clean:
	rm -f $(OUTDIR)/game_full
	rm -rf *.dSYM
	@echo "Aufgeraeumt."

# ============================================================================
# HILFSTEXTE
# ============================================================================

help:
	@echo ""
	@echo "Retro RPG Framework - Full Version"
	@echo "==================================="
	@echo ""
	@echo "Verfuegbare Targets:"
	@echo ""
	@echo "  raylib   - raylib-Version mit allen Features (Standard)"
	@echo "  clean    - Kompilierte Dateien loeschen"
	@echo ""
	@echo "Features:"
	@echo "  - Quest-System mit NPC-Dialogen"
	@echo "  - Bewegende Gegner (Enemy-AI)"
	@echo "  - Extended Map Support (.emap)"
	@echo "  - Autotiling fuer Wasser"
	@echo "  - Victory-Screen bei Quest-Abschluss"
	@echo ""
	@echo "Beispiel:"
	@echo "  make raylib    # Baut die Full-Version"
	@echo "  ./game_full    # Startet das Spiel"
	@echo ""
