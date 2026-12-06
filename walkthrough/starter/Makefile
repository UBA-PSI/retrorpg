# Startgerüst für das eigene Spiel (Kapitel 5): drei Stufen, je eine Datei.
#
#   make stufe1 stufe2 stufe3    bauen (alle drei, oder nur die gewünschte)
#   make debug                   mit Speicherprüfung (AddressSanitizer): ./stufe3_debug
#                                (debug_optionen.c blendet Speicherlecks fremder Bibliotheken aus)
#   make clean                   aufräumen
#
# Voraussetzung: raylib (Mac: brew install raylib; Linux: bash tools/install-raylib-linux.sh).

# make setzt CC selbst auf "cc"; wir nehmen clang, außer Sie geben etwas anderes an (make CC=gcc)
ifeq ($(origin CC),default)
CC = clang
endif
EXTRA ?=
CFLAGS = -std=c11 -Wall -Wextra -pedantic -g $(EXTRA)

# wie in full-fancy/Makefile: pkg-config, sonst der übliche Homebrew-Pfad
RAYLIB_CFLAGS = $(shell pkg-config --cflags raylib 2>/dev/null || echo "-I/opt/homebrew/include")
RAYLIB_LIBS = $(shell pkg-config --libs raylib 2>/dev/null || echo "-L/opt/homebrew/lib -lraylib -framework OpenGL -framework Cocoa -framework IOKit -framework CoreAudio -framework CoreVideo")

.PHONY: all debug clean

all: stufe1 stufe2 stufe3

stufe1 stufe2 stufe3: %: %.c
	$(CC) $(CFLAGS) $(RAYLIB_CFLAGS) -o $@ $< $(RAYLIB_LIBS)

debug: stufe1_debug stufe2_debug stufe3_debug

stufe1_debug stufe2_debug stufe3_debug: %_debug: %.c debug_optionen.c
	$(CC) $(CFLAGS) -O0 -fsanitize=address -fno-omit-frame-pointer $(RAYLIB_CFLAGS) -o $@ $< debug_optionen.c $(RAYLIB_LIBS)

clean:
	rm -rf stufe1 stufe2 stufe3 stufe1_debug stufe2_debug stufe3_debug *.dSYM
