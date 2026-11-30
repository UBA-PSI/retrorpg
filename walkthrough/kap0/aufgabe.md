# Kapitel 0: Gegner dazu, Schwert näher

Das Spiel besteht aus Programm und Daten. In dieser Aufgabe ändern Sie nur Daten, nicht den C-Code.

## Aufgabe

1. Öffnen Sie `full-fancy/data/entities.txt` in Ihrem Editor.
2. Rücken Sie das Schwert näher an den Start: Aus `ITEM 28 30 sword` wird `ITEM 29 30 sword`.
3. Fügen Sie unter `# --- Gegner ---` eine neue Zeile ein: `ENEMY 37 30 slime wander`
   (Typ, x, y, Sprite, Verhalten). Der Gegner steht damit 7 Kacheln rechts von Ihnen und wandert zufällig umher.
4. Bauen und starten Sie das Spiel:

   ```bash
   cd full-fancy
   make raylib
   ./game_fancy
   ```

5. Beobachten Sie: Was passiert, wenn Sie zum Gegner laufen, bevor Sie das Schwert geholt haben? Und was, wenn Sie das Schwert vorher einsammeln?

## Hinweise

- Das Spiel startet bei Kachel (30, 30). Positionen sind Kachelkoordinaten: x nach rechts, y nach unten.
- Ohne Schwert endet die Berührung mit einem Gegner im Game Over. Mit Schwert besiegen Sie ihn.
- Sehen Sie den neuen Gegner nicht, oder startet das Spiel gar nicht mehr? Prüfen Sie zuerst, ob in der neuen Zeile genau fünf Wörter stehen (Typ, x, y, Sprite, Verhalten) und ob alles klein geschrieben ist.
  Steht der Gegner an einer anderen Stelle, als Sie erwarten, ändern Sie x oder y um 1 und starten Sie neu.
- Probieren Sie später `chase` statt `wander`: Dann verfolgt der Gegner Sie, sobald Sie ihm näher als 6 Kacheln kommen. Setzen Sie ihn dafür weiter weg, sonst bleibt Ihnen keine Zeit, das Schwert zu holen.

## Musterlösung

`walkthrough/kap0/loesung.patch` zeigt genau diese beiden Änderungen. Anwenden: `git apply walkthrough/kap0/loesung.patch`.
Diese Lösung ist in keinem Tag enthalten (Kapitel 0 hat keinen Checkpoint-Tag).
