# Kapitel 0: Gegner dazu, Schwert näher

Das Spiel besteht aus Programm und Daten. In dieser Aufgabe ändern Sie nur Daten, nicht den C-Code.

## Aufgabe

1. Öffnen Sie `full-fancy/data/entities.txt` in Ihrem Editor.
2. Rücken Sie das Schwert näher an den Start: Aus `ITEM 28 30 sword` wird `ITEM 29 30 sword`.
3. Fügen Sie unter `# --- Gegner ---` eine neue Zeile ein: `ENEMY 35 30 bat chase`
   (Typ, x, y, Sprite, Verhalten).
4. Bauen und starten Sie das Spiel:

   ```bash
   cd full-fancy
   make raylib
   ./game_fancy
   ```

5. Beobachten Sie: Was passiert, wenn Sie zuerst zur Fledermaus laufen, statt das Schwert zu holen?

## Hinweise

- Das Spiel startet bei Kachel (30, 30). Positionen sind Kachelkoordinaten: x nach rechts, y nach unten.
- Ohne Schwert endet die Berührung mit einem Gegner im Game Over. Mit Schwert besiegen Sie ihn.
- Funktioniert das Spiel nach der Änderung nicht mehr? Prüfen Sie, ob in der neuen Zeile genau fünf Wörter stehen und ob (35, 30) keine Wand ist.

## Musterlösung

`walkthrough/kap0/loesung.patch` zeigt genau diese beiden Änderungen. Anwenden: `git apply walkthrough/kap0/loesung.patch`.
