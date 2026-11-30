#!/usr/bin/env bash
# Baut alle Web-Varianten des Walkthroughs (emscripten) und sammelt sie in full-fancy/web-dist/.
#
#   tools/web/build-all.sh [--ref REF] [--out DIR] [--install ZIELORDNER] [--only name,name]
#
#   --ref REF       Git-Stand, der gebaut wird (Standard: HEAD). WORKTREE = Arbeitskopie samt
#                   uncommitteter Aenderungen (nur zum Ausprobieren).
#   --out DIR       Ausgabeordner (Standard: full-fancy/web-dist)
#   --install ZIEL  kopiert danach genau die ausgelieferten Dateien nach ZIEL, z.B.
#                   ~/r/psi-infzone-walkthrough/content/lectures/5.5-retrorpg/walkthrough/spiel/
#   --only a,b      nur diese Varianten bauen
#
# Voraussetzungen: emsdk (EMSDK, Standard ~/.cache/emsdk), raylib fuer PLATFORM_WEB
# (RAYLIB_WEB, Standard ~/.cache/raylib-web), python3 (nur zum Lesen von varianten.json).
# Siehe walkthrough/BEFUNDE.md.
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
REF=HEAD
OUT="$REPO/full-fancy/web-dist"
INSTALL=""
ONLY=""
while [ $# -gt 0 ]; do
  case "$1" in
    --ref) REF="$2"; shift 2;;
    --out) OUT="$(mkdir -p "$2" && cd "$2" && pwd)"; shift 2;;
    --install) INSTALL="$2"; shift 2;;
    --only) ONLY="$2"; shift 2;;
    -h|--help) sed -n '2,16p' "$0"; exit 0;;
    *) echo "Unbekannte Option: $1" >&2; exit 2;;
  esac
done

EMSDK="${EMSDK:-$HOME/.cache/emsdk}"
[ -f "$EMSDK/emsdk_env.sh" ] || { echo "emsdk fehlt: $EMSDK (siehe walkthrough/BEFUNDE.md)" >&2; exit 1; }
# shellcheck disable=SC1091
source "$EMSDK/emsdk_env.sh" >/dev/null 2>&1

VARDIR="$REPO/walkthrough/varianten"
TMP="$(mktemp -d "${TMPDIR:-/tmp}/retrorpg-web.XXXXXX")"
trap 'rm -rf "$TMP"' EXIT

mkdir -p "$OUT"
rm -f "$OUT"/retrorpg-*.js "$OUT"/retrorpg-*.wasm "$OUT"/retrorpg-assets.data "$OUT"/varianten.json

export_tree() {  # $1 = Zielordner
  mkdir -p "$1"
  if [ "$REF" = WORKTREE ]; then
    (cd "$REPO" && tar --exclude=web-dist --exclude=.git -cf - .) | tar -xf - -C "$1"
  else
    git -C "$REPO" archive "$REF" | tar -xf - -C "$1"
  fi
}

NAMES="$(python3 -I -c "import json,sys; print(' '.join(json.load(open(sys.argv[1]))['varianten']))" "$VARDIR/varianten.json")"
[ -n "$ONLY" ] && NAMES="${ONLY//,/ }"

FIRST=1
for V in $NAMES; do
  echo "=== Variante $V ==="
  T="$TMP/$V"
  export_tree "$T"
  if [ -f "$VARDIR/$V.patch" ]; then
    (cd "$T" && git apply --whitespace=nowarn "$VARDIR/$V.patch")
  fi
  DEFS=""
  [ -f "$VARDIR/$V.defs" ] && DEFS="$(cat "$VARDIR/$V.defs")"
  (cd "$T/full-fancy" && make web VARIANTE="$V" WEB_DEFS="$DEFS" WEBOUT="$OUT" >/dev/null)
  if [ "$FIRST" = 1 ]; then
    (cd "$T/full-fancy" && make web-assets WEBOUT="$OUT" >/dev/null)
    FIRST=0
  fi
  rm -rf "$T"
done

# varianten.json mit Dateigroessen ergaenzen
python3 -I - "$VARDIR/varianten.json" "$OUT" <<'PY'
import json, os, sys
src, out = sys.argv[1:3]
d = json.load(open(src))
d.pop("_hinweis", None)
for name, v in d["varianten"].items():
    for ext in ("js", "wasm"):
        p = os.path.join(out, f"retrorpg-{name}.{ext}")
        v.setdefault("bytes", {})[ext] = os.path.getsize(p) if os.path.exists(p) else None
d["assets"] = {e: os.path.getsize(os.path.join(out, f"retrorpg-assets.{e}")) for e in ("js", "data")}
json.dump(d, open(os.path.join(out, "varianten.json"), "w"), indent=2, ensure_ascii=False)
PY
cp "$REPO/tools/web/shell-test.html" "$OUT/"

echo
echo "Ergebnis in $OUT:"
ls -la "$OUT" | sed 's/^/  /'

if [ -n "$INSTALL" ]; then
  mkdir -p "$INSTALL"
  cp "$OUT"/retrorpg-assets.js "$OUT"/retrorpg-assets.data "$OUT"/varianten.json "$INSTALL"/
  for V in $NAMES; do cp "$OUT/retrorpg-$V.js" "$OUT/retrorpg-$V.wasm" "$INSTALL"/; done
  # Poster (falls vorhanden)
  for P in "$REPO"/walkthrough/posters/poster-*.jpg; do [ -f "$P" ] && cp "$P" "$INSTALL"/; done
  echo "Installiert nach $INSTALL"
fi
