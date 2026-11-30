/**
 * @file audio.c
 * @brief Audio-System Implementierung mit raylib
 *
 * Verwendet raylib's Audio-Funktionen für Musik-Streaming und Sound-Effekte.
 * Alle Audio-Dateien werden aus dem ../audio/ Verzeichnis geladen.
 *
 * HINWEIS: In der ASCII-Version (ohne raylib) werden Stub-Funktionen verwendet.
 */

#include "audio.h"

/* Prüfen ob raylib verfügbar ist (wird bei raylib-Builds gesetzt) */
#if defined(__APPLE__) || defined(__linux__)
#include <dlfcn.h>
#endif

/* Raylib nur einbinden wenn wir die raylib-Version bauen */
#ifdef USE_RAYLIB_AUDIO
#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/* Pfade zu den Audio-Dateien */
#ifdef PLATFORM_WEB
/* Web-Build: nur die benutzten Dateien als OGG, siehe audio/web/LIZENZEN.md */
#define AUDIO_PATH "../audio/web/"
#define MUSIC_PATH AUDIO_PATH
#define MUSIC_PATH_VICTORY AUDIO_PATH
#define SFX_BATTLE_PATH AUDIO_PATH
#define SFX_INVENTORY_PATH AUDIO_PATH
#define SFX_FOOTSTEPS_PATH AUDIO_PATH "step/"
#define SFX_EXT ".ogg"
#define MUSIC_FILE_OVERWORLD "overworld.ogg"
#define MUSIC_FILE_BATTLE "overworld.ogg"  /* im Web: derselbe Loop */
#define MUSIC_FILE_VICTORY "victory.ogg"
#else
#define AUDIO_PATH "../audio/"
#define MUSIC_PATH AUDIO_PATH "Legends Retro Loops by Josh James Lin CC BY 4.0/normal/"
#define MUSIC_PATH_VICTORY AUDIO_PATH "Legends Retro Loops by Josh James Lin CC BY 4.0/with-enemy/"
#define SFX_BATTLE_PATH AUDIO_PATH "RPG Sound Pack/battle/"
#define SFX_INVENTORY_PATH AUDIO_PATH "RPG Sound Pack/inventory/"
#define SFX_FOOTSTEPS_PATH AUDIO_PATH "footsteps-ogg-cc0/grass/"
#define SFX_EXT ".wav"
#define MUSIC_FILE_OVERWORLD "New Beginnings 92 BPM Loop.wav"
#define MUSIC_FILE_BATTLE "Silver Creek 117 BPM Loop.wav"
#define MUSIC_FILE_VICTORY "Legacies 120 BPM Loop.wav"
#endif

/*
 * =============================================================================
 * STATISCHE VARIABLEN
 * =============================================================================
 */

/** Audio aktiviert? */
static bool audio_enabled = true;

/** Audio-Device initialisiert? */
static bool audio_initialized = false;

/** Aktuelle Hintergrundmusik */
static Music current_music = {0};
static bool music_loaded = false;
static float music_volume = 0.5f;

/** Sound-Effekte (vorgeladen) */
static Sound sfx_pickup = {0};
static Sound sfx_hit = {0};
#define NUM_STEP_SOUNDS 9
static Sound sfx_step[NUM_STEP_SOUNDS] = {0};  /* Alle Schritt-Sounds für maximale Variation */
static int last_step_index = -1;  /* Letzter gespielter Sound (für Wiederholungsvermeidung) */
static Sound sfx_enemy_die = {0};
static Sound sfx_player_die = {0};

static float sfx_volume = 0.7f;

/*
 * =============================================================================
 * HILFSFUNKTIONEN
 * =============================================================================
 */

/**
 * Lädt einen Sound sicher (mit Fehlerprüfung)
 */
static Sound load_sound_safe(const char *path)
{
    if (!FileExists(path))
    {
        printf("Audio: Sound nicht gefunden: %s\n", path);
        return (Sound){0};
    }

    Sound s = LoadSound(path);
    if (s.frameCount == 0)
    {
        printf("Audio: Konnte Sound nicht laden: %s\n", path);
    }
    return s;
}

/*
 * =============================================================================
 * PUBLIC API
 * =============================================================================
 */

void audio_init(void)
{
    if (audio_initialized) return;

    printf("Audio: Initialisiere...\n");

    /* Zufallsgenerator für Sound-Variation initialisieren */
    srand((unsigned int)time(NULL));

    InitAudioDevice();

    if (!IsAudioDeviceReady())
    {
        printf("Audio: Kein Audio-Device verfügbar, Audio deaktiviert.\n");
        audio_enabled = false;
        return;
    }

    audio_initialized = true;

    /* Sound-Effekte vorladen */
    printf("Audio: Lade Sound-Effekte...\n");

    /* Pickup Sound (Münze/Item) */
    sfx_pickup = load_sound_safe(SFX_INVENTORY_PATH "coin" SFX_EXT);

    /* Hit Sound (Schwert) */
    sfx_hit = load_sound_safe(SFX_BATTLE_PATH "swing" SFX_EXT);

    /* Schritt-Sounds (alle laden für maximale Variation) */
    for (int i = 0; i < NUM_STEP_SOUNDS; i++)
    {
        char step_path[512];
        snprintf(step_path, sizeof(step_path), "%s%d.ogg", SFX_FOOTSTEPS_PATH, i);
        sfx_step[i] = load_sound_safe(step_path);
    }

    /* Enemy Death (magischer Sound) */
    sfx_enemy_die = load_sound_safe(SFX_BATTLE_PATH "magic1" SFX_EXT);

    /* Player Death (Schwert-Klang) */
    sfx_player_die = load_sound_safe(SFX_BATTLE_PATH "sword-unsheathe" SFX_EXT);

    /* Lautstärken setzen */
    audio_set_sfx_volume(sfx_volume);

    printf("Audio: Initialisierung abgeschlossen.\n");
}

void audio_cleanup(void)
{
    if (!audio_initialized) return;

    printf("Audio: Räume auf...\n");

    /* Musik freigeben */
    if (music_loaded)
    {
        StopMusicStream(current_music);
        UnloadMusicStream(current_music);
        music_loaded = false;
    }

    /* Sound-Effekte freigeben */
    if (sfx_pickup.frameCount > 0) UnloadSound(sfx_pickup);
    if (sfx_hit.frameCount > 0) UnloadSound(sfx_hit);
    for (int i = 0; i < NUM_STEP_SOUNDS; i++)
    {
        if (sfx_step[i].frameCount > 0) UnloadSound(sfx_step[i]);
    }
    if (sfx_enemy_die.frameCount > 0) UnloadSound(sfx_enemy_die);
    if (sfx_player_die.frameCount > 0) UnloadSound(sfx_player_die);

    CloseAudioDevice();
    audio_initialized = false;

    printf("Audio: Beendet.\n");
}

/* WALK-BEGIN: audio-update */
void audio_update(void)
{
    if (!audio_enabled || !audio_initialized || !music_loaded) return;

    UpdateMusicStream(current_music);
}
/* WALK-END: audio-update */

void audio_play_music(const char *name)
{
    if (!audio_enabled || !audio_initialized) return;

    /* Alte Musik stoppen und freigeben */
    if (music_loaded)
    {
        StopMusicStream(current_music);
        UnloadMusicStream(current_music);
        music_loaded = false;
    }

    /* Pfad bauen */
    char path[512];

    if (strcmp(name, "overworld") == 0)
    {
        snprintf(path, sizeof(path), "%s%s", MUSIC_PATH, MUSIC_FILE_OVERWORLD);
    }
    else if (strcmp(name, "battle") == 0)
    {
        snprintf(path, sizeof(path), "%s%s", MUSIC_PATH, MUSIC_FILE_BATTLE);
    }
    else if (strcmp(name, "victory") == 0)
    {
        snprintf(path, sizeof(path), "%s%s", MUSIC_PATH_VICTORY, MUSIC_FILE_VICTORY);
    }
    else
    {
        printf("Audio: Unbekannter Musik-Track: %s\n", name);
        return;
    }

    if (!FileExists(path))
    {
        printf("Audio: Musik-Datei nicht gefunden: %s\n", path);
        return;
    }

    /* WALK-BEGIN: play-music */
    printf("Audio: Lade Musik: %s\n", name);

    current_music = LoadMusicStream(path);
    if (current_music.frameCount == 0)
    {
        printf("Audio: Konnte Musik nicht laden: %s\n", path);
        return;
    }

    current_music.looping = true;
    SetMusicVolume(current_music, music_volume);
    PlayMusicStream(current_music);
    music_loaded = true;
    /* WALK-END: play-music */

    printf("Audio: Musik gestartet: %s\n", name);
}

void audio_stop_music(void)
{
    if (!audio_initialized || !music_loaded) return;

    StopMusicStream(current_music);
}

void audio_set_music_volume(float vol)
{
    music_volume = vol;
    if (vol < 0.0f) music_volume = 0.0f;
    if (vol > 1.0f) music_volume = 1.0f;

    if (music_loaded)
    {
        SetMusicVolume(current_music, music_volume);
    }
}

/* WALK-BEGIN: play-sfx */
void audio_play_sfx(const char *name)
{
    if (!audio_enabled || !audio_initialized) return;

    Sound *s = NULL;

    if (strcmp(name, "pickup") == 0)
    {
        s = &sfx_pickup;
    }
    else if (strcmp(name, "hit") == 0)
    {
        s = &sfx_hit;
    }
    else if (strcmp(name, "step") == 0)
    {
        /* Zufälliger Schritt-Sound für Variation (nie denselben zweimal hintereinander) */
        int idx;
        do {
            idx = rand() % NUM_STEP_SOUNDS;
        } while (idx == last_step_index && NUM_STEP_SOUNDS > 1);
        last_step_index = idx;

        s = &sfx_step[idx];

        /* Deutliche Pitch-Variation (0.7 - 1.3) für hörbare Unterschiede */
        if (s != NULL && s->frameCount > 0)
        {
            float pitch = 0.7f + ((float)rand() / (float)RAND_MAX) * 0.6f;
            SetSoundPitch(*s, pitch);
            PlaySound(*s);
            return;  /* Früher Return, da wir den Sound schon gespielt haben */
        }
    }
    else if (strcmp(name, "enemy_die") == 0)
    {
        s = &sfx_enemy_die;
    }
    else if (strcmp(name, "player_die") == 0)
    {
        s = &sfx_player_die;
    }
    else
    {
        printf("Audio: Unbekannter SFX: %s\n", name);
        return;
    }

    if (s != NULL && s->frameCount > 0)
    {
        PlaySound(*s);
    }
}
/* WALK-END: play-sfx */

void audio_set_sfx_volume(float vol)
{
    sfx_volume = vol;
    if (vol < 0.0f) sfx_volume = 0.0f;
    if (vol > 1.0f) sfx_volume = 1.0f;

    /* Lautstärke für alle SFX setzen */
    if (sfx_pickup.frameCount > 0) SetSoundVolume(sfx_pickup, sfx_volume);
    if (sfx_hit.frameCount > 0) SetSoundVolume(sfx_hit, sfx_volume);
    for (int i = 0; i < NUM_STEP_SOUNDS; i++)
    {
        if (sfx_step[i].frameCount > 0) SetSoundVolume(sfx_step[i], sfx_volume * 0.3f);  /* Schritte leiser */
    }
    if (sfx_enemy_die.frameCount > 0) SetSoundVolume(sfx_enemy_die, sfx_volume);
    if (sfx_player_die.frameCount > 0) SetSoundVolume(sfx_player_die, sfx_volume);
}

void audio_set_enabled(bool enabled)
{
    audio_enabled = enabled;

    if (!enabled && music_loaded)
    {
        StopMusicStream(current_music);
    }
    else if (enabled && music_loaded)
    {
        PlayMusicStream(current_music);
    }
}

bool audio_is_enabled(void)
{
    return audio_enabled && audio_initialized;
}

#else /* USE_RAYLIB_AUDIO nicht definiert -> Stub-Funktionen */

/*
 * =============================================================================
 * STUB-FUNKTIONEN (für ASCII-Version ohne raylib)
 * =============================================================================
 */

void audio_init(void) { }
void audio_cleanup(void) { }
void audio_update(void) { }
void audio_play_music(const char *name) { (void)name; }
void audio_stop_music(void) { }
void audio_set_music_volume(float vol) { (void)vol; }
void audio_play_sfx(const char *name) { (void)name; }
void audio_set_sfx_volume(float vol) { (void)vol; }
void audio_set_enabled(bool enabled) { (void)enabled; }
bool audio_is_enabled(void) { return false; }

#endif /* USE_RAYLIB_AUDIO */
