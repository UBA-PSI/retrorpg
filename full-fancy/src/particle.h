/**
 * @file particle.h
 * @brief Partikel-Effekte (Staub, Funken, Glitzern, Konfetti)
 *
 * Ein Partikel ist ein winziger farbiger Punkt, der ein paar Frames lang
 * durch die Gegend fliegt und dann verschwindet. Viele Partikel zusammen
 * ergeben Effekte wie Staubwolken oder Explosionen.
 *
 * Konzepte in dieser Datei:
 * - Ein zweiter Datentyp in DERSELBEN generischen Liste (list.h).
 *   Die Liste speichert void*, deshalb ist es ihr egal, ob ein Node auf
 *   eine Entity oder auf ein Particle zeigt.
 * - Viele kleine Heap-Objekte: jedes Partikel wird mit malloc() angelegt
 *   und mit free() wieder freigegeben, sobald seine Lebenszeit um ist.
 * - Loeschen WAEHREND man die Liste durchlaeuft (siehe particles_update).
 *
 * Die Partikel gehoeren zur Spiellogik (game.c erzeugt sie), gezeichnet
 * werden sie im Frontend (render_raylib.c). Deshalb kommt hier kein raylib vor.
 */

#ifndef PARTICLE_H
#define PARTICLE_H

#include "list.h"

/*
 * ============================================================================
 * PARTIKEL-STRUKTUR
 * ============================================================================
 *
 * Positionen sind in TILE-Koordinaten wie bei Spieler und Entities,
 * aber als float: Ein Partikel kann zwischen zwei Kacheln sein.
 * x = 12.5 bedeutet "in der Mitte von Kachel 12".
 *
 * Jeden Frame passiert:
 *   x  = x + vx          (Bewegung)
 *   vy = vy + gravity    (Schwerkraft zieht nach unten)
 *   life = life - 1      (Partikel altert)
 *
 * Bei life == 0 wird das Partikel geloescht.
 */
typedef struct {
    float x, y;        /**< Position in Tiles */
    float vx, vy;      /**< Geschwindigkeit in Tiles pro Frame */
    float gravity;     /**< wird jeden Frame zu vy addiert */
    float size;        /**< Kantenlaenge in Pixeln */
    int life;          /**< verbleibende Lebenszeit in Frames */
    int max_life;      /**< Lebenszeit beim Erzeugen (zum Ausblenden) */
    unsigned char r, g, b;  /**< Farbe (Rot, Gruen, Blau, je 0-255) */
} Particle;

/*
 * ============================================================================
 * EFFEKTE
 * ============================================================================
 *
 * Jede Funktion erzeugt mehrere Partikel auf einmal und haengt sie vorne
 * an die Liste an. Darum bekommen alle einen Node** (wie add_to_list):
 * Der Listenkopf aendert sich bei jedem Einfuegen.
 *
 * tile_x / tile_y ist die Kachel, auf der der Effekt startet.
 */

/** Kleine Staubwolke unter den Fuessen (beim Laufen) */
void particles_dust(Node **particles, int tile_x, int tile_y);

/** Funkenregen, wenn ein Gegner besiegt wird */
void particles_explosion(Node **particles, int tile_x, int tile_y);

/** Kurzer heller Funkenschlag, wenn das Schwert einen Gegner trifft */
void particles_hit(Node **particles, int tile_x, int tile_y);

/** Goldenes Glitzern, wenn ein Item aufgehoben wird */
void particles_sparkle(Node **particles, int tile_x, int tile_y);

/** Konfetti, das von oben ueber den sichtbaren Bereich faellt (Sieg) */
void particles_confetti(Node **particles, int cam_x, int cam_y, int width_in_tiles);

/*
 * ============================================================================
 * VERWALTUNG
 * ============================================================================
 */

/** Bewegt alle Partikel einen Frame weiter und loescht abgelaufene */
void particles_update(Node **particles);

/** Gibt alle Partikel UND alle Nodes frei (Liste ist danach leer) */
void particles_free_all(Node **particles);

#endif /* PARTICLE_H */
