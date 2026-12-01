#!/usr/bin/env bash
# Erzeugt die Checkpoint-Tags walk-00 ... walk-05.
#
#   walkthrough/tags.sh [BASIS]       BASIS = Commit fuer walk-00 (Standard: HEAD)
#
# walk-00 ist der Startstand (Web-Build, Marker, Varianten, Doku). walk-01 ... walk-04 sind eine
# Seitenkette aus losgeloesten Commits: jeder wendet walkthrough/kapN/loesung.patch auf den
# Vorgaenger an. Der Zweig (walkthrough) bleibt unberuehrt. Zusatzaufgaben (zusatz.patch) sind
# nicht in den Tags. kap0/loesung.patch (Gegner und Schwert in entities.txt) gehoert zu keinem Tag.
#
# Idempotent: erneutes Ausfuehren verschiebt die Tags (annotiert, -f). Die Commits der Seitenkette
# bekommen feste Zeitstempel (Datum von BASIS), gleiche Eingaben ergeben gleiche Hashes.
# Gepusht wird nichts; zum Veroeffentlichen: git push origin walk-00 walk-01 walk-02 walk-03 walk-04 walk-05
set -euo pipefail

cd "$(git rev-parse --show-toplevel)"
BASIS="$(git rev-parse --verify "${1:-HEAD}^{commit}")"
DATUM="$(git log -1 --format=%cI "$BASIS")"
TRAILER="Co-Authored-By: Claude Sonnet 5.5 <noreply@anthropic.com>"

git tag -a -f -m "walk-00: Startstand (Web-Build, Marker, Varianten, Doku)" walk-00 "$BASIS" >/dev/null
echo "walk-00 -> $(git rev-parse --short walk-00)"

TMP="$(mktemp -d "${TMPDIR:-/tmp}/retrorpg-tags.XXXXXX")"
cleanup() { git worktree remove --force "$TMP/wt" >/dev/null 2>&1 || true; rm -rf "$TMP"; }
trap cleanup EXIT
git worktree add --detach "$TMP/wt" "$BASIS" >/dev/null

TITEL=(
  [1]="Game Loop und Ton: MOVE_DELAY 6, Position per printf"
  [2]="Welt: eigene Insel in walk_karte.txt, anderer Busch fuer TILE_TREE"
  [3]="Figuren: Player.steps und Schritte im HUD"
  [4]="Listen: count_enemies() und Gegner im HUD"
  [5]="Kampf: Leben, Unverwundbarkeit, Rueckstoss"
)
for N in 1 2 3 4 5; do
  (
    cd "$TMP/wt"
    git apply --index "walkthrough/kap$N/loesung.patch"
    GIT_AUTHOR_DATE="$DATUM" GIT_COMMITTER_DATE="$DATUM" \
      git commit -q -m "walk-0$N: Musterstand nach Kapitel $N" -m "${TITEL[$N]}" -m "$TRAILER"
    GIT_COMMITTER_DATE="$DATUM" git tag -a -f -m "walk-0$N: Musterstand nach Kapitel $N (${TITEL[$N]})" "walk-0$N" >/dev/null
  )
  echo "walk-0$N -> $(git rev-parse --short "walk-0$N")"
done
echo
git diff --stat walk-00 walk-05 | tail -12
