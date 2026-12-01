# Kapitel 5: Eine Regel im fremden Spiel ändern

Ausgangspunkt: Tag `walk-04` (`git checkout walk-04`). Die Aufgabe ist freiwillig und zur Inspiration gedacht:
Sie ändern eine Spielregel in einem Programm, das Sie nicht selbst geschrieben haben. Die Stufen bauen aufeinander
auf, jede für sich lässt sich bauen und spielen. Stufe (c) ist für alle, die mehr wollen.

## Was heute passiert

Die Fledermaus hat zwei Lebenspunkte (`hp`), verschwindet aber schon beim Anrempeln. Mit Schwert besiegt die Berührung
sie sofort, ohne Schwert endet das Spiel sofort. Der Schwerthieb (`player_attack`) zieht dagegen einen Lebenspunkt ab.
Das Ziel: Wer einen Gegner berührt, verliert ein Leben (der Spieler bekommt `hp`, 3 Stück). Gegner schädigt nur noch
der Schwerthieb.

## Aufgabe

1. **Beobachten.** Spielen Sie das Original (im Browser oder nativ, `cd full-fancy && make raylib && ./game_fancy`).
   Gehen Sie mit und ohne Schwert in eine Fledermaus.
2. **Finden.** In `full-fancy/src/interaction.c` löschen genau zwei Stellen einen Gegner: `enemy-contact`
   (in `check_player_collision`, `case ENTITY_ENEMY`) und `enemy-killed` (in `player_attack`). Welche davon soll
   bleiben?
3. **(a) Leben.** `player.h`: Ergänzen Sie im `Player` ein Feld `int hp;` und ein `#define PLAYER_MAX_HP 3`.
   `player.c`: Setzen Sie `hp` in `player_init` auf `PLAYER_MAX_HP`. `interaction.c`: Im Zweig
   `ENTITY_ENEMY` bekommt der **Spieler** `hp--`. Gegner wird dort nicht mehr gelöscht (kein `delete_from_list`,
   kein `free_entity`). Die Unterscheidung nach `has_sword` entfällt: Mit und ohne Schwert kostet der Kontakt ein
   Leben. Ersetzen Sie den ganzen `if`/`else`-Block. Bei `hp <= 0` gilt wie bisher `alive = false`. `render_raylib.c`, Marker `hud`: Zeigen Sie
   `Leben: <Zahl>` ganz links an (vor dem Schwert-Icon), `x_offset` dahinter um die Textbreite vergrößern. Die Vorlage steht direkt daneben bei den Inventar-Namen:
   `x_offset += (int)MeasureTextEx(game_font, text, 32, 3.2f).x + 20;` (mit Ihrem Text in `text`).
   Bauen und spielen Sie. **Frage:** Warum sind Sie nach einem Rempler sofort tot?
   (Tipp: Wie oft pro Sekunde läuft `check_player_collision`, und wo steht der Gegner danach?)
4. **(b) Unverwundbarkeit.** Ergänzen Sie `int hurt_timer;` im `Player` (in `player_init` auf 0). Im Zweig
   `ENTITY_ENEMY`: Ist `hurt_timer > 0`, passiert nichts (`break`). Sonst setzen Sie nach `hp--` den Timer auf
   `HURT_DURATION` (`#define HURT_DURATION 60`, also etwa eine Sekunde). In `game.c` zählen Sie `hurt_timer`
   herunter, direkt neben `attack_timer`. In `render_raylib.c`, `draw_player`, soll der Spieler blinken, solange der
   Timer läuft: Vorbild ist das Blinken der Gegner mit `hit_timer` (`(timer / 3) % 2 == 0`; die Zahl bestimmt die Blinkgeschwindigkeit, die Musterlösung nimmt 4).
5. **(c) Rückstoß, wer mag.** Beim Treffer wird der Spieler ein Feld entgegen seiner Blickrichtung geschoben, sofern
   dort weder eine Wand (`map_is_solid`) noch eine andere Entity steht. Vorbild ist der Rückstoß in `player_attack` (Kommentar `/* Rückstoß: ein Feld in Schlagrichtung … */`).
   Die Funktion braucht dafür die Karte; die Signatur wird zu
   `void check_player_collision(Player *player, Map *map, Node **entities, Node **particles)`
   (Prototyp in `interaction.h`, beide Aufrufe in `game.c` mit `&game->map` ergänzen). Danach muss die Kamera dem
   Spieler folgen: `camera_center_on(...)` nach dem zweiten Aufruf.
6. **Ausprobieren.** Spielen Sie die Quest zu Ende (verfolgende Fledermäuse inklusive). Verändern Sie `HURT_DURATION`
   auf 30 und auf 120: Wie fühlt sich das an? Und: Wo würden Sie noch eingreifen, wenn Gegner dem Spieler mehr als ein
   Leben nehmen sollen? Noch eine Denkfrage zu (c): Kommt die Fledermaus von hinten, schiebt „entgegen der
   Blickrichtung“ den Spieler auf ihre Seite. Wie würden Sie die Richtung stattdessen aus den Positionen berechnen?

## Hinweise

- `hp` bei Gegnern und beim Spieler sind zwei verschiedene Felder in zwei verschiedenen Structs.
- Steht der Gegner nach (c) trotzdem auf Ihrem Feld (der Rückstoß fand keinen freien Platz), treten Sie erst einen
  Schritt weg. Der Schwerthieb trifft nur das Feld vor Ihnen.
- Nach (c) sollte der Compiler Sie auf alle Aufrufe hinweisen, die noch die alte Signatur benutzen.
- Weiter mit dem eigenen Spiel: Startgerüst unter `walkthrough/starter/` (siehe dortige `README.md`).

## Musterlösung

`git diff walk-04 walk-05` (Tag `walk-05`). Dort ist (c) mit einer kleinen Hilfsfunktion `knock_back` umgesetzt.

## Werkstatt (freiwillig)

Weitere kleine Aufgaben auf Basis von `walk-05` liegen unter `walkthrough/werkstatt/` (Herzen statt Zahl, Heiltrank,
`facing_to_delta`).
