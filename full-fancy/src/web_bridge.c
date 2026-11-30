/**
 * @file web_bridge.c
 * @brief Kleine Bruecke zwischen Browser-Seite (JavaScript) und Spiel (nur Web-Build)
 *
 * Die Walkthrough-Seite hat einen Ton-Knopf. Er ruft diese Funktion auf
 * (Module.ccall('wt_set_audio', ...)). Der native Build kompiliert diese
 * Datei nicht mit.
 */

#ifdef PLATFORM_WEB

#include <emscripten.h>
#include "audio.h"

/** Schaltet Musik und Soundeffekte an (1) oder aus (0). */
EMSCRIPTEN_KEEPALIVE
void wt_set_audio(int an)
{
    audio_set_enabled(an != 0);
}

#endif /* PLATFORM_WEB */
