#!/usr/bin/env bash
# Prueft den Walkthrough-Stand komplett (Exit-Code != 0 bei Fehlern):
#   - Marker in jedem Tag (check-markers.py)
#   - natives `make raylib` je Tag, ohne mehr Warnungen als walk-00
#   - Web-Build (Variante original) je Tag, wenn emsdk da ist (Option --no-web ueberspringt)
#   - jede zusatz.patch auf ihrem Tag: baut nativ, ohne neue Warnungen
#   - Startgeruest (walkthrough/starter): stufe1 bis stufe3 und make debug bauen mit -Werror
#   - Werkstatt (walkthrough/werkstatt/*.patch) auf walk-05: Patch wendet an, baut, ohne neue Warnungen
#   - kap0/loesung.patch und alle Varianten-Patches lassen sich anwenden und bauen
#   - Varianten mit Feld "ref" in varianten.json (z.B. k5-leben auf walk-05): Stand baut nativ und, wenn emsdk da ist, im Web
#   - git diff walk-00 walk-04 und walk-04 walk-05 enthalten nur die erwarteten Dateien
# Voraussetzung: Tags existieren (walkthrough/tags.sh).
set -uo pipefail
cd "$(git rev-parse --show-toplevel)"
WEB=1; [ "${1:-}" = "--no-web" ] && WEB=0
EMSDK="${EMSDK:-$HOME/.cache/emsdk}"
[ -f "$EMSDK/emsdk_env.sh" ] || WEB=0
[ "$WEB" = 1 ] && source "$EMSDK/emsdk_env.sh" >/dev/null 2>&1

TMP="$(mktemp -d "${TMPDIR:-/tmp}/retrorpg-check.XXXXXX")"
trap 'rm -rf "$TMP"' EXIT
FEHLER=0
ok()   { printf '  ok     %s\n' "$*"; }
fail() { printf '  FEHLER %s\n' "$*"; FEHLER=$((FEHLER+1)); }

baue() {  # $1 = Ordner, $2 = Name; setzt WARN
  if (cd "$1/full-fancy" && make raylib >"$1/build.log" 2>&1); then
    WARN="$(grep -c 'warning:' "$1/build.log" || true)"; return 0
  else WARN=-1; return 1; fi
}
tree() { mkdir -p "$TMP/$2" && git archive "$1" | tar -x -C "$TMP/$2"; }

echo "== Tags: Marker, nativer Build, Web-Build =="
BASIS_WARN=""
for T in walk-00 walk-01 walk-02 walk-03 walk-04 walk-05; do
  git rev-parse --verify -q "$T^{commit}" >/dev/null || { fail "$T fehlt (walkthrough/tags.sh ausfuehren)"; continue; }
  tree "$T" "$T"
  python3 -I "$TMP/$T/walkthrough/check-markers.py" "$TMP/$T" >/dev/null && ok "$T Marker" || fail "$T Marker"
  if baue "$TMP/$T" "$T"; then
    [ -z "$BASIS_WARN" ] && BASIS_WARN="$WARN"
    if [ "$WARN" -le "$BASIS_WARN" ]; then ok "$T nativ gebaut, Warnungen: $WARN"; else fail "$T hat $WARN Warnungen (walk-00: $BASIS_WARN)"; fi
  else fail "$T nativer Build"; fi
  if [ "$WEB" = 1 ]; then
    (cd "$TMP/$T/full-fancy" && make web WEBOUT="$TMP/web-$T" VARIANTE=original >"$TMP/$T/web.log" 2>&1) && ok "$T Web-Build" || fail "$T Web-Build (siehe $TMP/$T/web.log)"
  fi
done

echo "== Zusatzaufgaben =="
for N in 1 2 3 4 5; do
  P="walkthrough/kap$N/zusatz.patch"
  if [ ! -f "$P" ]; then ok "kap$N: keine Zusatzaufgabe"; continue; fi
  tree "walk-0$N" "zusatz$N"
  if (cd "$TMP/zusatz$N" && git apply --check "$OLDPWD/$P" && git apply "$OLDPWD/$P"); then
    if baue "$TMP/zusatz$N" z; then
      [ "$WARN" -le "${BASIS_WARN:-0}" ] && ok "kap$N zusatz.patch baut, Warnungen: $WARN" || fail "kap$N zusatz.patch: $WARN Warnungen"
    else fail "kap$N zusatz.patch baut nicht"; fi
  else fail "kap$N zusatz.patch laesst sich nicht auf walk-0$N anwenden"; fi
done

echo "== kap0 und Varianten =="
tree walk-00 k0
if (cd "$TMP/k0" && git apply "$OLDPWD/walkthrough/kap0/loesung.patch"); then
  ok "kap0/loesung.patch laesst sich auf walk-00 anwenden"
  N="$(grep -Ev '^(#|[[:space:]]*$)' "$TMP/k0/full-fancy/data/entities.txt" | wc -l | tr -d ' ')"
  M="$(grep -Ev '^(#|[[:space:]]*$)' full-fancy/data/entities.txt | wc -l | tr -d ' ')"
  [ "$N" = "$((M+1))" ] && ok "entities.txt: $M -> $N Eintraege" || fail "entities.txt: $M -> $N Eintraege (erwartet +1)"
else fail "kap0/loesung.patch"; fi
for P in walkthrough/varianten/*.patch; do
  V="$(basename "$P" .patch)"; tree walk-00 "v-$V"
  if (cd "$TMP/v-$V" && git apply "$OLDPWD/$P"); then
    baue "$TMP/v-$V" v && ok "Variante $V: Patch wendet an, baut nativ (Warnungen: $WARN)" || fail "Variante $V baut nicht"
  else fail "Variante $V: Patch laesst sich nicht anwenden"; fi
done

for V in $(python3 -I -c "import json,sys; print(' '.join(n for n,v in json.load(open(sys.argv[1]))['varianten'].items() if v.get('ref')))" walkthrough/varianten/varianten.json); do
  R="$(python3 -I -c "import json,sys; print(json.load(open(sys.argv[1]))['varianten'][sys.argv[2]]['ref'])" walkthrough/varianten/varianten.json "$V")"
  if ! git rev-parse --verify -q "$R^{commit}" >/dev/null; then fail "Variante $V: ref $R fehlt"; continue; fi
  tree "$R" "vr-$V"
  if baue "$TMP/vr-$V" v; then
    [ "$WARN" -le "${BASIS_WARN:-0}" ] && ok "Variante $V (ref $R) baut nativ (Warnungen: $WARN)" || fail "Variante $V (ref $R): $WARN Warnungen"
  else fail "Variante $V (ref $R) baut nativ nicht"; fi
  if [ "$WEB" = 1 ]; then
    (cd "$TMP/vr-$V/full-fancy" && make web WEBOUT="$TMP/web-vr-$V" VARIANTE="$V" >"$TMP/vr-$V/web.log" 2>&1) && ok "Variante $V (ref $R) Web-Build" || fail "Variante $V Web-Build (siehe $TMP/vr-$V/web.log)"
  fi
done

echo "== Startgeruest =="
tree walk-00 starter
if (cd "$TMP/starter/walkthrough/starter" && make stufe1 stufe2 stufe3 debug EXTRA=-Werror >"$TMP/starter.log" 2>&1); then
  ok "Startgeruest: stufe1, stufe2, stufe3 und make debug bauen ohne Warnungen (-Werror)"
else fail "Startgeruest baut nicht (siehe $TMP/starter.log)"; fi

echo "== Werkstatt (auf walk-05) =="
for P in walkthrough/werkstatt/*.patch; do
  [ -f "$P" ] || continue
  V="$(basename "$P" .patch)"; tree walk-05 "w-$V"
  if (cd "$TMP/w-$V" && git apply "$OLDPWD/$P"); then
    if baue "$TMP/w-$V" w; then
      [ "$WARN" -le "${BASIS_WARN:-0}" ] && ok "Werkstatt $V: Patch wendet an, baut nativ (Warnungen: $WARN)" || fail "Werkstatt $V: $WARN Warnungen"
    else fail "Werkstatt $V baut nicht"; fi
  else fail "Werkstatt $V: Patch laesst sich nicht auf walk-05 anwenden"; fi
done

echo "== Aenderungen walk-00 .. walk-05 =="
ERWARTET="full-fancy/src/game.c full-fancy/src/game.h full-fancy/src/player.c full-fancy/src/player.h full-fancy/src/render_raylib.c assets/maps/walk_karte.txt"
for F in $(git diff --name-only walk-00 walk-04); do
  case " $ERWARTET " in *" $F "*) ;; *) fail "unerwartete Datei im Diff: $F";; esac
done
[ "$FEHLER" = 0 ] && ok "nur erwartete Dateien: $(git diff --name-only walk-00 walk-04 | tr '\n' ' ')"
ERWARTET5="full-fancy/src/entity.h full-fancy/src/interaction.c full-fancy/src/interaction.h full-fancy/src/game.c full-fancy/src/player.c full-fancy/src/player.h full-fancy/src/render_raylib.c"
F5=0
for F in $(git diff --name-only walk-04 walk-05); do
  case " $ERWARTET5 " in *" $F "*) ;; *) fail "unerwartete Datei im Diff walk-04..walk-05: $F"; F5=1;; esac
done
[ "$F5" = 0 ] && ok "walk-04..walk-05: nur erwartete Dateien: $(git diff --name-only walk-04 walk-05 | tr '\n' ' ')"

echo
if [ "$FEHLER" = 0 ]; then echo "ALLES GRUEN"; else echo "$FEHLER FEHLER"; exit 1; fi
