/**
 * @file audio.h
 * @brief Audio-System fuer Musik und Sound-Effekte
 *
 * Einfaches Interface fuer das Audio-System. Studis muessen nur
 * audio_play_sfx("name") und audio_play_music("name") aufrufen.
 *
 * HINWEIS: Audio ist nur in der raylib-Version verfuegbar.
 * In der ASCII-Version wird Audio automatisch deaktiviert.
 */

#ifndef AUDIO_H
#define AUDIO_H

#include <stdbool.h>

/**
 * @brief Initialisiert das Audio-System
 *
 * Laedt alle Sound-Effekte vor und bereitet das Musik-Streaming vor.
 * Muss einmal beim Spielstart aufgerufen werden.
 */
void audio_init(void);

/**
 * @brief Raeumt das Audio-System auf
 *
 * Gibt alle geladenen Sounds und Musik frei.
 * Muss beim Spielende aufgerufen werden.
 */
void audio_cleanup(void);

/**
 * @brief Aktualisiert das Audio-System
 *
 * Muss jeden Frame aufgerufen werden fuer Musik-Streaming.
 */
void audio_update(void);

/**
 * @brief Spielt Hintergrundmusik ab
 *
 * Verfuegbare Tracks:
 * - "overworld" - Hauptwelt-Musik
 *
 * @param name Name des Musik-Tracks (ohne Pfad/Extension)
 */
void audio_play_music(const char *name);

/**
 * @brief Stoppt die aktuelle Musik
 */
void audio_stop_music(void);

/**
 * @brief Setzt die Musik-Lautstaerke
 *
 * @param vol Lautstaerke von 0.0 (stumm) bis 1.0 (voll)
 */
void audio_set_music_volume(float vol);

/**
 * @brief Spielt einen Sound-Effekt ab
 *
 * Verfuegbare Effekte:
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
 * @brief Setzt die SFX-Lautstaerke
 *
 * @param vol Lautstaerke von 0.0 (stumm) bis 1.0 (voll)
 */
void audio_set_sfx_volume(float vol);

/**
 * @brief Aktiviert/Deaktiviert Audio komplett
 *
 * Nuetzlich fuer die ASCII-Version oder wenn kein Audio-Device verfuegbar.
 *
 * @param enabled true = Audio an, false = Audio aus
 */
void audio_set_enabled(bool enabled);

/**
 * @brief Prueft ob Audio aktiviert ist
 *
 * @return true wenn Audio aktiviert ist
 */
bool audio_is_enabled(void);

#endif /* AUDIO_H */
