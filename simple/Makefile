# ============================================================================
# Makefile fuer Retro RPG Framework - Simple Version
# ============================================================================
#
# Build-Targets:
#   make ascii-live   - ASCII-Version mit leeren Stubs (vor Live-Coding)
#   make ascii-ref    - ASCII-Version mit fertiger Implementierung
#   make raylib-live  - raylib-Version mit leeren Stubs
#   make raylib-ref   - raylib-Version mit fertiger Implementierung
#   make clean        - Aufraeumen
#
# ============================================================================

# Compiler
CC = clang
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g

# raylib-Konfiguration
RAYLIB_CFLAGS = $(shell pkg-config --cflags raylib 2>/dev/null || echo "-I/opt/homebrew/include")
RAYLIB_LIBS = $(shell pkg-config --libs raylib 2>/dev/null || echo "-L/opt/homebrew/lib -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreAudio -framework CoreVideo")

# Quelldateien
SHARED_SRC = shared/game.c shared/map.c shared/player.c shared/audio.c \
             shared/interaction.c shared/entity_loader.c

LIVE_SRC = live/entity.c live/list.c
REF_SRC = ref/entity.c ref/list.c

ASCII_SRC = shared/main_ascii.c shared/render_ascii.c
RAYLIB_SRC = shared/main_raylib.c shared/render_raylib.c

# Include-Pfad
INCLUDES = -Ishared

# Ausgabe-Verzeichnis
OUTDIR = .

# ============================================================================
# BUILD TARGETS
# ============================================================================

.PHONY: all ascii-live ascii-ref raylib-live raylib-ref clean

all: ascii-ref raylib-ref

# --- ASCII Versionen ---

ascii-live: $(SHARED_SRC) $(LIVE_SRC) $(ASCII_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(OUTDIR)/game_ascii $^
	@echo ""
	@echo "=== ASCII-Live gebaut ==="
	@echo "Starte mit: ./game_ascii"
	@echo ""

ascii-ref: $(SHARED_SRC) $(REF_SRC) $(ASCII_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) -o $(OUTDIR)/game_ascii $^
	@echo ""
	@echo "=== ASCII-Ref gebaut ==="
	@echo "Starte mit: ./game_ascii"
	@echo ""

# --- raylib Versionen ---

raylib-live: $(SHARED_SRC) $(LIVE_SRC) $(RAYLIB_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(RAYLIB_CFLAGS) -DUSE_RAYLIB_AUDIO -o $(OUTDIR)/game_raylib $^ $(RAYLIB_LIBS)
	@echo ""
	@echo "=== raylib-Live gebaut ==="
	@echo "Starte mit: ./game_raylib"
	@echo ""

raylib-ref: $(SHARED_SRC) $(REF_SRC) $(RAYLIB_SRC)
	$(CC) $(CFLAGS) $(INCLUDES) $(RAYLIB_CFLAGS) -DUSE_RAYLIB_AUDIO -o $(OUTDIR)/game_raylib $^ $(RAYLIB_LIBS)
	@echo ""
	@echo "=== raylib-Ref gebaut ==="
	@echo "Starte mit: ./game_raylib"
	@echo ""

# --- Aufraeumen ---

clean:
	rm -f $(OUTDIR)/game_ascii $(OUTDIR)/game_raylib
	rm -rf *.dSYM
	@echo "Aufgeraeumt."

# ============================================================================
# HILFSTEXTE
# ============================================================================

help:
	@echo ""
	@echo "Retro RPG Framework - Simple Version"
	@echo "====================================="
	@echo ""
	@echo "Verfuegbare Targets:"
	@echo ""
	@echo "  ascii-live   - ASCII-Version mit leeren Stubs"
	@echo "  ascii-ref    - ASCII-Version mit fertiger Implementierung"
	@echo "  raylib-live  - raylib-Version mit leeren Stubs"
	@echo "  raylib-ref   - raylib-Version mit fertiger Implementierung"
	@echo ""
	@echo "  clean        - Kompilierte Dateien loeschen"
	@echo ""
	@echo "Beispiel:"
	@echo "  make raylib-ref    # Baut die raylib-Version"
	@echo "  ./game_raylib      # Startet das Spiel"
	@echo ""
