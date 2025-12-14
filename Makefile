# ============================================================================
# Retro RPG Framework - Haupt-Makefile
# ============================================================================
#
# Dieses Makefile delegiert an die Unterverzeichnisse:
# - simple/     : Didaktische Version fuer Erstsemester
# - full/       : Feature-komplette Version mit Quest-System
# - full-fancy/ : Version mit Multi-Layer .emap Map
#
# ============================================================================

.PHONY: help simple-ascii-live simple-ascii-ref simple-raylib-live simple-raylib-ref full full-fancy clean

# Standard-Target
help:
	@echo ""
	@echo "Retro RPG Framework"
	@echo "==================="
	@echo ""
	@echo "SIMPLE VERSION (fuer Vorlesung):"
	@echo "  make simple-ascii-live   - ASCII mit leeren Stubs"
	@echo "  make simple-ascii-ref    - ASCII mit fertiger Implementierung"
	@echo "  make simple-raylib-live  - raylib mit leeren Stubs"
	@echo "  make simple-raylib-ref   - raylib mit fertiger Implementierung"
	@echo ""
	@echo "FULL VERSION (alle Features):"
	@echo "  make full                - raylib mit Quest/Dialog/Enemy-AI"
	@echo "  make full-fancy          - wie full, aber mit Multi-Layer .emap Map"
	@echo ""
	@echo "SONSTIGES:"
	@echo "  make clean               - Alle kompilierten Dateien loeschen"
	@echo ""

# --- Simple Version ---

simple-ascii-live:
	$(MAKE) -C simple ascii-live

simple-ascii-ref:
	$(MAKE) -C simple ascii-ref

simple-raylib-live:
	$(MAKE) -C simple raylib-live

simple-raylib-ref:
	$(MAKE) -C simple raylib-ref

# --- Full Version ---

full:
	$(MAKE) -C full raylib

full-fancy:
	$(MAKE) -C full-fancy raylib

# --- Aufraeumen ---

clean:
	$(MAKE) -C simple clean
	$(MAKE) -C full clean
	-$(MAKE) -C full-fancy clean 2>/dev/null || true
	@echo "Alles aufgeraeumt."
