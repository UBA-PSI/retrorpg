/**
 * @file audio.h
 * @brief Audio-System fuer Musik und Sound-Effekte
 *
 * Einfaches Interface fuer das Audio-System:
 * audio_play_sfx("name") und audio_play_music("name") aufrufen.
 *
 * HINWEIS: Der Ton läuft über raylib. Gibt es kein Audio-Gerät, bleibt das
 * Spiel stumm, läuft aber weiter.
 */

#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

/* WALK-BEGIN: audio-api */
/**
 * @brief Initialisiert das Audio-System
 *
 * Lädt alle Sound-Effekte vor und bereitet das Musik-Streaming vor.
 * Muss einmal beim Spielstart aufgerufen werden.
 */
void audio_init(void);

/**
 * @brief Räumt das Audio-System auf
 *
 * Gibt alle geladenen Sounds und Musik frei.
 * Muss beim Spielende aufgerufen werden.
 */
void audio_cleanup(void);

/**
 * @brief Aktualisiert das Audio-System
 *
 * Muss jeden Frame aufgerufen werden für Musik-Streaming.
 */
void audio_update(void);

/**
 * @brief Spielt Hintergrundmusik ab
 *
 * Verfügbare Tracks:
 * - "overworld" - Hauptwelt-Musik
 * - "battle"    - Kampf-Musik
 * - "victory"   - Sieges-Musik
 *
 * @param name Name des Musik-Tracks (ohne Pfad/Extension)
 */
void audio_play_music(const char *name);

/**
 * @brief Stoppt die aktuelle Musik
 */
void audio_stop_music(void);

/**
 * @brief Setzt die Musik-Lautstärke
 *
 * @param vol Lautstärke von 0.0 (stumm) bis 1.0 (voll)
 */
void audio_set_music_volume(float vol);

/**
 * @brief Spielt einen Sound-Effekt ab
 *
 * Verfügbare Effekte:
 * - "pickup"     - Item eingesammelt
 * - "hit"        - Treffer (Schwert)
 * - "step"       - Schritt (Bewegung)
 * - "enemy_die"  - Gegner besiegt
 * - "player_die" - Spieler gestorben
 *
 * @param name Name des Sound-Effekts
 */
void audio_play_sfx(const char *name);

/**
 * @brief Setzt die SFX-Lautstärke
 *
 * @param vol Lautstärke von 0.0 (stumm) bis 1.0 (voll)
 */
void audio_set_sfx_volume(float vol);

/**
 * @brief Aktiviert/Deaktiviert Audio komplett
 *
 * Zum Stummschalten (Taste M) oder wenn kein Audio-Gerät verfügbar ist.
 *
 * @param enabled true = Audio an, false = Audio aus
 */
void audio_set_enabled(bool enabled);

/**
 * @brief Prüft ob Audio aktiviert ist
 *
 * @return true wenn Audio aktiviert ist
 */
bool audio_is_enabled(void);
/* WALK-END: audio-api */

#endif /* AUDIO_H */
