/**
 * @file particle.c
 * @brief Partikel-Effekte als verkettete Liste
 *
 * Jedes Partikel ist ein eigenes Heap-Objekt (malloc) und haengt als
 * Node in einer Liste. Das ist dieselbe Liste aus list.c, die auch die
 * Entities verwaltet.
 *
 *   game->particles
 *        |
 *        v
 *   [Node] -> [Node] -> [Node] -> NULL
 *     |         |         |
 *     v         v         v
 *  Particle  Particle  Particle     (jeweils mit malloc angelegt)
 */

#include <stdlib.h>
#include "particle.h"

/* ============================================================================
 * HILFSFUNKTIONEN
 * ============================================================================ */

/**
 * Liefert eine Zufallszahl zwischen min und max (als float).
 *
 * rand() liefert eine ganze Zahl zwischen 0 und RAND_MAX.
 * Geteilt durch RAND_MAX ergibt das eine Zahl zwischen 0.0 und 1.0,
 * die wir dann auf den Bereich [min, max] strecken.
 */
static float random_between(float min, float max)  /* static: nur in dieser Datei sichtbar, siehe map.c */
{
    float zero_to_one = (float)rand() / (float)RAND_MAX;
    return min + zero_to_one * (max - min);
}

/**
 * Legt EIN Partikel auf dem Heap an und haengt es an die Liste.
 *
 * Das ist genau dasselbe Muster wie bei create_entity() + add_to_list():
 *   1. Speicher mit malloc() holen
 *   2. Felder befuellen
 *   3. Pointer in die Liste einhaengen
 */
static void spawn(Node **particles, float x, float y, float vx, float vy,
                  float gravity, float size, int life,
                  unsigned char r, unsigned char g, unsigned char b)
{
    Particle *p = malloc(sizeof(Particle));
    if (p == NULL)
    {
        return;  /* Kein Speicher mehr? Dann eben ein Partikel weniger. */
    }

    p->x = x;
    p->y = y;
    p->vx = vx;
    p->vy = vy;
    p->gravity = gravity;
    p->size = size;
    p->life = life;
    p->max_life = life;
    p->r = r;
    p->g = g;
    p->b = b;

    add_to_list(particles, p);
}

/* ============================================================================
 * EFFEKTE
 * ============================================================================
 *
 * Alle Effekte funktionieren gleich: In einer Schleife werden N Partikel
 * mit leicht zufaelligen Werten erzeugt. Nur die Zahlen unterscheiden sich:
 * Farbe, Geschwindigkeit, Lebenszeit, Schwerkraft.
 */

void particles_dust(Node **particles, int tile_x, int tile_y)
{
    for (int i = 0; i < 5; i++)
    {
        /* Startpunkt: unten in der Mitte der Kachel (bei den Fuessen) */
        float x = tile_x + 0.5f + random_between(-0.2f, 0.2f);
        float y = tile_y + 0.9f;

        /* Langsam zur Seite und etwas nach oben, hellbraun-grau */
        spawn(particles, x, y,
              random_between(-0.015f, 0.015f), random_between(-0.02f, -0.005f),
              0.0f, random_between(3, 6), 20 + rand() % 10,
              200, 190, 170);
    }
}

void particles_explosion(Node **particles, int tile_x, int tile_y)
{
    for (int i = 0; i < 40; i++)
    {
        /* Funken fliegen in alle Richtungen und fallen dann runter */
        float vx = random_between(-0.12f, 0.12f);
        float vy = random_between(-0.18f, 0.02f);

        /* Zufaellig gelb, orange oder rot */
        unsigned char g = (unsigned char)(60 + rand() % 180);

        spawn(particles, tile_x + 0.5f, tile_y + 0.5f, vx, vy,
              0.006f, random_between(4, 8), 30 + rand() % 25,
              255, g, 40);
    }
}

void particles_hit(Node **particles, int tile_x, int tile_y)
{
    for (int i = 0; i < 14; i++)
    {
        /* Schnelle, kurzlebige weiße Funken */
        spawn(particles, tile_x + 0.5f, tile_y + 0.5f,
              random_between(-0.15f, 0.15f), random_between(-0.15f, 0.15f),
              0.0f, random_between(3, 6), 10 + rand() % 8,
              255, 255, 200);
    }
}

void particles_sparkle(Node **particles, int tile_x, int tile_y)
{
    for (int i = 0; i < 25; i++)
    {
        /* Goldene Punkte steigen langsam auf (negative Schwerkraft) */
        float x = tile_x + 0.5f + random_between(-0.4f, 0.4f);
        float y = tile_y + 0.5f + random_between(-0.3f, 0.3f);

        spawn(particles, x, y,
              random_between(-0.01f, 0.01f), random_between(-0.04f, -0.01f),
              -0.0005f, random_between(3, 6), 40 + rand() % 30,
              255, 215 + rand() % 40, 80);
    }
}

void particles_confetti(Node **particles, int cam_x, int cam_y, int width_in_tiles)
{
    /* Bunte Farben fuer Konfetti (ein Array von Farb-Dreiergruppen) */
    unsigned char colors[5][3] = {
        {255,  80,  80},   /* rot */
        {255, 215,   0},   /* gold */
        { 80, 200, 255},   /* hellblau */
        {120, 230, 100},   /* gruen */
        {230, 120, 255}    /* lila */
    };

    for (int i = 0; i < 3; i++)
    {
        int c = rand() % 5;

        /* Irgendwo oberhalb des sichtbaren Bereichs starten */
        float x = cam_x + random_between(0, (float)width_in_tiles);
        float y = cam_y - 0.5f;

        spawn(particles, x, y,
              random_between(-0.02f, 0.02f), random_between(0.03f, 0.08f),
              0.0005f, random_between(5, 9), 240,
              colors[c][0], colors[c][1], colors[c][2]);
    }
}

/* ============================================================================
 * VERWALTUNG
 * ============================================================================ */

/**
 * Bewegt alle Partikel und loescht die abgelaufenen.
 *
 * VORSICHT: LOESCHEN WAEHREND DES DURCHLAUFENS
 * --------------------------------------------
 * Die uebliche Schleife sieht so aus:
 *
 *   while (curr != NULL) {
 *       ...
 *       curr = curr->next;
 *   }
 *
 * Wenn wir aber den aktuellen Node loeschen, wird sein Speicher
 * freigegeben. Danach ist curr->next verboten (Zugriff auf
 * freigegebenen Speicher = "use after free")!
 *
 * Loesung: Den Nachfolger merken, BEVOR wir loeschen.
 *
 *   Node *next = curr->next;   // merken
 *   ... evtl. curr loeschen ...
 *   curr = next;               // gemerkten Wert benutzen
 */
void particles_update(Node **particles)
{
    Node *curr = *particles;

    while (curr != NULL)
    {
        /* 1. Nachfolger merken, solange curr noch gueltig ist */
        Node *next = curr->next;

        Particle *p = (Particle *)curr->data;

        /* 2. Physik: bewegen, Schwerkraft, altern */
        p->x += p->vx;
        p->y += p->vy;
        p->vy += p->gravity;
        p->life--;

        /* 3. Abgelaufen? Erst aus der Liste aushängen, dann freigeben
         *    (wie bei den Entities). So zeigt die Liste nie auf
         *    freigegebenem Speicher; p wird danach nicht mehr benutzt. */
        if (p->life <= 0)
        {
            delete_from_list(particles, p);
            free(p);
        }

        /* 4. Weiter mit dem gemerkten Nachfolger */
        curr = next;
    }
}

/**
 * Gibt alle Partikel frei.
 *
 * Zwei Schritte, weil free_list() nur die Nodes freigibt:
 *   1. Daten (Particle) freigeben
 *   2. Nodes freigeben
 */
void particles_free_all(Node **particles)
{
    Node *curr = *particles;
    while (curr != NULL)
    {
        free(curr->data);
        curr = curr->next;
    }
    free_list(particles);
}
