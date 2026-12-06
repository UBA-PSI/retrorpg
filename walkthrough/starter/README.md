# Startgerüst für Ihr eigenes Spiel

Drei kleine, lauffähige Programme (raylib, C11), jedes in einer Datei. Sie sind freiwillig und
dienen zur Inspiration: Nehmen Sie sich eine Stufe, ändern Sie sie nach Belieben.

| Datei | Inhalt |
|---|---|
| `stufe1.c` | Fenster, Game Loop, eine Figur, Punkteanzeige |
| `stufe2.c` | Titel- und Endbildschirm (`enum`, `switch`), Münze und Gegner, Leben und Unverwundbarkeit, Ton |
| `stufe3.c` | viele Gegner als verkettete Liste (`malloc`, Löschen mit `prev`/`curr`, Aufräumen) |
| `debug_optionen.c` | nur für `make debug`: blendet Speicherlecks fremder Bibliotheken (X11, Grafiktreiber) aus, nicht anfassen |

```bash
make stufe1 && ./stufe1       # ebenso stufe2, stufe3
make debug && ./stufe3_debug  # mit Speicherprüfung (AddressSanitizer)
```

raylib: Mac `brew install raylib`, Linux `bash tools/install-raylib-linux.sh` (im Hauptordner des Repos).
Kopieren Sie den Ordner gern an einen eigenen Ort und arbeiten Sie dort weiter. `ton.ogg` (nur Stufe 2)
muss neben dem Programm liegen. Ohne Tonausgabe (zum Beispiel im Kurs-Container) läuft das Spiel stumm weiter.

Der Code steht unter derselben Lizenz wie das Repo; die Herkunft von `ton.ogg` steht in `LIZENZ.txt`.
