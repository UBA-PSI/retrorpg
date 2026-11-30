# Audio im Web-Build: Quellen und Lizenzen

Dieser Ordner enthaelt nur die Dateien, die der Web-Build (`make web`) wirklich laedt,
als OGG (Vorbis). Der native Build benutzt weiter die Originale in den Nachbarordnern
(`audio/Legends Retro Loops .../`, `audio/RPG Sound Pack/`, `audio/footsteps-ogg-cc0/`).

| Datei(en) | Quelle | Lizenz | Bearbeitung |
|---|---|---|---|
| `overworld.ogg` | Josh James Lin, "Legends Retro Loops", *New Beginnings 92 BPM Loop* | CC BY 4.0 (https://creativecommons.org/licenses/by/4.0/) | WAV zu OGG, Qualitaet q2 (oggenc), sonst unveraendert |
| `victory.ogg` | Josh James Lin, "Legends Retro Loops", *Legacies 120 BPM Loop* (Ordner with-enemy) | CC BY 4.0 | die ersten 32 Sekunden (16 Takte), WAV zu OGG q2 |
| `step/0.ogg` ... `step/8.ogg` | "footstep-grass" von swuing (https://freesound.org/people/swuing/sounds/38874/) | CC BY 3.0 laut `license.txt` im Original-Ordner (obwohl der Ordnername "cc0" lautet; Namensnennung noetig) | unveraendert kopiert |
| `coin.ogg`, `swing.ogg`, `magic1.ogg`, `sword-unsheathe.ogg` | "RPG Sound Pack" von artisticdude (OpenGameArt) | CC0 laut Quelle; im Repo liegt keine Lizenzdatei | WAV zu OGG q3 |

Im Web-Build gibt es nur einen Musik-Loop fuer "overworld" und "battle" (`overworld.ogg`);
"victory" spielt `victory.ogg`. Der Titel "battle" wird im Spiel nirgends angefordert.

Namensnennung (fuer Fusszeilen, Abspann, Beschreibung):

> Musik: Josh James Lin, Legends Retro Loops (CC BY 4.0). Schritte: swuing, freesound.org (CC BY 3.0).
> Soundeffekte: artisticdude, RPG Sound Pack (CC0). Grafik: Pipoya (RPG Tileset 32x32, FREE RPG Character Sprites NEKONIN). Schrift: monogram von datagoblin (CC0).

## Neu erzeugen

```bash
M="audio/Legends Retro Loops by Josh James Lin CC BY 4.0"
ffmpeg -i "$M/normal/New Beginnings 92 BPM Loop.wav" -f wav - | oggenc -q 2 -Q -o audio/web/overworld.ogg -
ffmpeg -i "$M/with-enemy/Legacies 120 BPM Loop.wav" -t 32 -f wav - | oggenc -q 2 -Q -o audio/web/victory.ogg -
# SFX: ffmpeg ... | oggenc -q 3 ...   (ffmpeg dieses Rechners hat keinen libvorbis-Encoder, oggenc kommt aus brew install vorbis-tools)
```
