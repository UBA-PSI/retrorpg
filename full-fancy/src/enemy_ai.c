/**
 * @file enemy_ai.c
 * @brief Einfache Gegner-KI (zufaellige Bewegung)
 *
 * Diese Datei implementiert eine einfache KI fuer Gegner:
 * - Gegner bewegen sich zufaellig in eine der 4 Richtungen
 * - Bewegung erfolgt nur alle paar Frames (nicht jedes Frame)
 * - Gegner pruefen Kollisionen mit der Map
 *
 * Moegliche Erweiterungen:
 * - Gegner folgen dem Spieler (Pathfinding)
 * - Gegner patrouillieren auf festen Routen
 * - Verschiedene Gegner-Typen mit unterschiedlichem Verhalten
 */

#include <stdlib.h>
#include <time.h>
#include "entity.h"
#include "list.h"
#include "map.h"

/** Frames zwischen Gegner-Bewegungen (höher = langsamer) */
#define ENEMY_MOVE_DELAY 30

/** Flag ob Zufallsgenerator initialisiert wurde */
static bool rand_initialized = false;

/**
 * Initialisiert den Zufallsgenerator (einmalig).
 *
 * time(NULL) gibt die aktuelle Zeit als Seed.
 * Das sorgt dafür, dass die Zufallszahlen bei jedem
 * Programmstart anders sind.
 */
static void init_random(void)
{
    if (!rand_initialized)
    {
        srand(time(NULL));
        rand_initialized = true;
    }
}

/**
 * Aktualisiert alle Gegner-Entities.
 *
 * Diese Funktion wird jeden Frame aufgerufen und:
 * 1. Durchläuft alle Entities
 * 2. Für ENEMY-Entities: Erhöht move_timer
 * 3. Wenn Timer >= ENEMY_MOVE_DELAY: Bewege Gegner zufällig
 *
 * ALGORITHMUS für zufällige Bewegung:
 * - Wähle zufällig eine der 4 Richtungen
 * - Prüfe ob Zielposition frei ist (map_is_solid)
 * - Falls frei: Bewege Gegner
 * - Falls nicht frei: Nichts tun (nächstes Mal neue Richtung)
 *
 * @param entities Die Entity-Liste
 * @param map Pointer auf die Map (für Kollisionsprüfung)
 */
void update_enemies(Node *entities, Map *map)
{
    /* Zufallsgenerator initialisieren (nur beim ersten Aufruf) */
    init_random();

    /* Alle Entities durchlaufen */
    Node *curr = entities;

    while (curr != NULL)
    {
        /*
         * Daten aus Node holen
         *
         * curr->data ist void*, also müssen wir casten.
         * Wir wissen, dass es eine Entity* ist, weil wir
         * die Liste nur mit Entities befüllen.
         */
        Entity *e = (Entity *)curr->data;

        /* Nur Gegner bewegen */
        if (e->type == ENTITY_ENEMY)
        {
            /* Timer erhöhen */
            e->move_timer++;

            /* Zeit für Bewegung? */
            if (e->move_timer >= ENEMY_MOVE_DELAY)
            {
                /* Timer zurücksetzen */
                e->move_timer = 0;

                /*
                 * Zufällige Richtung wählen
                 *
                 * rand() gibt eine große Zufallszahl zurück.
                 * rand() % 4 gibt 0, 1, 2, oder 3.
                 */
                int direction = rand() % 4;

                /* Bewegungsvektor basierend auf Richtung */
                int dx = 0;
                int dy = 0;

                switch (direction)
                {
                    case 0:  /* Hoch */
                        dy = -1;
                        break;

                    case 1:  /* Runter */
                        dy = 1;
                        break;

                    case 2:  /* Links */
                        dx = -1;
                        break;

                    case 3:  /* Rechts */
                        dx = 1;
                        break;
                }

                /* Neue Position berechnen */
                int new_x = e->x + dx;
                int new_y = e->y + dy;

                /*
                 * Kollisionsprüfung
                 *
                 * Gegner dürfen nur auf freie Tiles gehen.
                 * (Genau wie der Spieler)
                 */
                if (!map_is_solid(map, new_x, new_y))
                {
                    /* Position aktualisieren */
                    e->x = new_x;
                    e->y = new_y;
                }

                /* Falls blockiert: Nichts tun, beim nächsten Mal
                 * wird eine neue zufällige Richtung gewählt */
            }
        }

        /* Zum nächsten Node */
        curr = curr->next;
    }
}
