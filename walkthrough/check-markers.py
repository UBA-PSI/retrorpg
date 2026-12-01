#!/usr/bin/env python3
"""Prueft die WALK-Marker im Quellbaum (Aufruf: check-markers.py [WURZEL]).

- jeder erwartete Marker kommt je Datei genau einmal als BEGIN und END vor (BEGIN vor END)
- keine unbekannten oder doppelten Marker
- zwischen BEGIN und END sind #if/#endif ausgeglichen (Marker kreuzen keine Praeprozessor-Grenzen)
- kein Marker liegt innerhalb eines #ifdef PLATFORM_WEB
Marker duerfen verschachtelt sein (get-input-move enthaelt step-sound usw.).
Exit-Code 1 bei Fehlern.
"""
import os, re, sys

ERWARTET = {
    "main_raylib.c": ["main-init", "game-loop"],
    "game.h": ["input-struct", "game-struct", "render-interface"],
    "game.c": ["map-path", "is-npc-at", "game-init-load", "game-update-move", "game-cleanup"],
    "render_raylib.c": ["move-delay", "get-input-move", "step-sound", "init-window", "render-frame-audio",
                        "render-order", "draw-map-loop", "draw-tile", "char-sprite-rect",
                        "draw-entities-loop", "hud", "count-nodes"],
    "map.h": ["tiletype-enum", "map-struct"],
    "map.c": ["char-to-tile", "map-load-ascii", "map-is-solid"],
    "player.h": ["player-struct"],
    "player.c": ["player-move"],
    "audio.h": ["audio-api"],
    "audio.c": ["audio-update", "play-sfx", "play-music"],
    "entity.h": ["entity-struct", "behavior-typedef"],
    "entity.c": ["create-entity", "free-entity"],
    "entity_loader.c": ["load-loop", "parse-line"],
    "list.h": ["node-struct"],
    "list.c": ["add-to-list", "delete-from-list", "free-list"],
    "interaction.c": ["pickup", "enemy-contact", "enemy-killed"],
    "enemy_ai.c": ["behavior-table"],
    # Startgeruest (Kapitel 5): Pfad relativ zur Wurzel
    "walkthrough/starter/stufe2.c": ["zustand", "kollision", "timer"],
}

root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..")
src = os.path.join(root, "full-fancy", "src")
RE = re.compile(r"/\* WALK-(BEGIN|END): ([a-z0-9-]+) \*/")
fehler = []
for datei, namen in ERWARTET.items():
    pfad = os.path.join(root, datei) if "/" in datei else os.path.join(src, datei)
    zeilen = open(pfad, encoding="utf-8").read().split("\n")
    begin, end, web = {}, {}, []
    tiefe = []          # Stapel der offenen #if, True wenn PLATFORM_WEB
    if_zaehler = [0]
    stand = {}          # name -> if-Tiefe bei BEGIN
    for i, z in enumerate(zeilen, 1):
        s = z.strip()
        if re.match(r"#\s*if", s):
            tiefe.append("PLATFORM_WEB" in s)
        elif re.match(r"#\s*endif", s):
            tiefe.pop()
        elif re.match(r"#\s*else", s) and tiefe:
            pass
        m = RE.search(z)
        if not m:
            continue
        art, name = m.groups()
        if any(tiefe):
            fehler.append(f"{datei}:{i}: Marker {name} liegt in #ifdef PLATFORM_WEB")
        d = begin if art == "BEGIN" else end
        if name in d:
            fehler.append(f"{datei}:{i}: {art} {name} doppelt")
        d[name] = i
        if art == "BEGIN":
            stand[name] = len(tiefe)
        elif name in stand and stand[name] != len(tiefe):
            fehler.append(f"{datei}:{i}: Marker {name} kreuzt eine #if-Grenze")
    for name in namen:
        if name not in begin or name not in end:
            fehler.append(f"{datei}: Marker {name} fehlt (BEGIN={name in begin}, END={name in end})")
        elif begin[name] >= end[name]:
            fehler.append(f"{datei}: Marker {name}: END vor BEGIN")
    for name in set(begin) | set(end):
        if name not in namen:
            fehler.append(f"{datei}: unbekannter Marker {name}")
    # Bilanz #if/#endif zwischen BEGIN und END
    for name in namen:
        if name in begin and name in end and begin[name] < end[name]:
            n = 0
            for z in zeilen[begin[name]:end[name] - 1]:
                s = z.strip()
                if re.match(r"#\s*if", s): n += 1
                elif re.match(r"#\s*endif", s): n -= 1
                if n < 0: break
            if n != 0:
                fehler.append(f"{datei}: Marker {name}: #if/#endif nicht ausgeglichen")

gesamt = sum(len(v) for v in ERWARTET.values())
if fehler:
    print("\n".join(fehler))
    print(f"FEHLER: {len(fehler)} Problem(e)")
    sys.exit(1)
print(f"Marker in Ordnung: {gesamt} Marker in {len(ERWARTET)} Dateien")
