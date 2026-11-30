# Kapitel 4: Gegner zählen

Ausgangspunkt: Tag `walk-03` (`git checkout walk-03`).

## Aufgabe

1. `full-fancy/src/game.c`: Schreiben Sie eine Funktion `int count_enemies(Node *list)`, die die
   Liste mit einer `for`-Schleife durchläuft (`for (Node *curr = list; curr != NULL; curr = curr->next)`),
   in jedem Node die Daten in ein `Entity *` umwandelt (`Entity *e = (Entity *)curr->data;`) und alle
   Einträge mit `type == ENTITY_ENEMY` zählt. Den Prototyp tragen Sie in `game.h` ein.
   Hinweis: `curr->data` ist ein `void *` (ein Zeiger ohne Typ, dazu mehr in einem späteren Kapitel). In C reicht auch
   `Entity *e = curr->data;` ohne Cast. Das Spiel schreibt den Cast überall aus, damit man sieht, wo der Typ "zurückgegeben" wird.
2. `full-fancy/src/render_raylib.c`, Marker `hud`: Zeigen Sie `Gegner: <Zahl>` an
   (`TextFormat("Gegner: %d", count_enemies(game->entities))`).
3. Bauen und starten Sie. Besiegen Sie einen Gegner: Sinkt die Zahl sofort?
   Drücken Sie `L`, um die Liste als Kette von Nodes zu sehen.

## Zusatzaufgabe (freiwillig)

Wenn der letzte Gegner fällt (die Zahl springt von 1 auf 0), spielen Sie einmal
`audio_play_sfx("pickup")` und geben Sie `Alle Gegner besiegt!` mit `printf` aus.
Vorschlag: `walkthrough/kap4/zusatz.patch`.

## Musterlösung

`git diff walk-03 walk-04` (Tag `walk-04`).
