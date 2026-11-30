/**
 * @file interaction.c
 * @brief Spieler-Entity-Interaktionen (Items, Gegner, NPCs)
 *
 * Diese Datei implementiert die Interaktion zwischen Spieler und Entities:
 * - Items einsammeln (Schwert gibt Kampffaehigkeit)
 * - Gegner-Kollision (mit Schwert: Gegner besiegen, ohne: Game Over)
 * - NPCs blockieren und koennen angesprochen werden
 * - Partikel-Effekte bei Einsammeln und Kampf
 */

#include <string.h>
#include "entity.h"
#include "list.h"
#include "player.h"
#include "map.h"
#include "audio.h"
#include "particle.h"

/**
 * Findet eine Entity an der angegebenen Position.
 *
 * Diese Hilfsfunktion durchsucht die Entity-Liste nach einer
 * Entity, die sich auf den angegebenen Koordinaten befindet.
 *
 * @param entities Die Entity-Liste
 * @param x X-Koordinate
 * @param y Y-Koordinate
 * @return Pointer auf die Entity, oder NULL wenn keine gefunden
 */
static Entity* find_entity_at(Node *entities, int x, int y)
{
    Node *curr = entities;

    while (curr != NULL)
    {
        Entity *e = (Entity *)curr->data;

        /* Position vergleichen */
        if (e->x == x && e->y == y)
        {
            return e;
        }

        curr = curr->next;
    }

    /* Keine Entity an dieser Position */
    return NULL;
}

/**
 * Prüft und handhabt Spieler-Entity-Kollisionen.
 *
 * Diese Funktion wird nach jeder Spielerbewegung aufgerufen.
 * Sie prüft, ob der Spieler auf der gleichen Position wie
 * eine Entity steht und führt entsprechende Aktionen aus.
 *
 * ITEM-KOLLISION:
 * - Spieler sammelt das Item ein
 * - Bei Schwert: has_sword wird true
 * - Item wird aus der Liste entfernt und freigegeben
 *
 * ENEMY-KOLLISION:
 * - Mit Schwert: Gegner wird besiegt (aus Liste entfernt)
 * - Ohne Schwert: Spieler stirbt (alive = false)
 *
 * NPC-KOLLISION:
 * - Aktuell: Nichts (Spieler kann durch NPCs laufen)
 * - Erweiterung: Dialog-System
 *
 * @param player Pointer auf den Spieler
 * @param entities Pointer auf den Listenhead-Pointer (kann modifiziert werden!)
 * @param particles Pointer auf den Partikel-Listenhead (für Effekte)
 */
void check_player_collision(Player *player, Node **entities, Node **particles)
{
    /* Entity an Spieler-Position suchen */
    Entity *e = find_entity_at(*entities, player->x, player->y);

    /* Keine Entity? Nichts zu tun */
    if (e == NULL)
    {
        return;
    }

    /* Aktion basierend auf Entity-Typ */
    switch (e->type)
    {
        case ENTITY_ITEM:
            /*
             * ITEM einsammeln
             *
             * Wir prüfen den Sprite-Namen um zu entscheiden,
             * welches Item es ist.
             */
            if (strstr(e->sprite, "sword") != NULL)
            {
                /* Schwert gefunden! */
                player->has_sword = true;
            }

            /* Effekt und Sound beim Einsammeln */
            particles_sparkle(particles, e->x, e->y);
            audio_play_sfx("pickup");
            /* Andere Items (Truhen etc.) könnten hier auch
             * spezielle Effekte haben */

            /*
             * Item aus der Liste entfernen
             *
             * WICHTIG: Reihenfolge beachten!
             * 1. Aus Liste entfernen (delete_from_list)
             * 2. Speicher freigeben (free_entity)
             *
             * Wenn wir erst free aufrufen, würde delete_from_list
             * auf ungültigen Speicher zugreifen!
             */
            delete_from_list(entities, e);
            free_entity(e);
            break;

        case ENTITY_ENEMY:
            /*
             * GEGNER-Kollision
             */
            if (player->has_sword)
            {
                /* Spieler hat Schwert: Gegner besiegen */
                audio_play_sfx("enemy_die");
                particles_explosion(particles, e->x, e->y);
                player->kills++;  /* Kill-Counter erhöhen */
                delete_from_list(entities, e);
                free_entity(e);
            }
            else
            {
                /*
                 * Spieler hat kein Schwert: GAME OVER
                 *
                 * Wir setzen nur alive auf false.
                 * Das Rendering und die Game-Loop prüfen diesen Wert
                 * und zeigen den Game-Over-Bildschirm.
                 */
                audio_play_sfx("hit");
                particles_explosion(particles, player->x, player->y);
                player->alive = false;
            }
            break;

        case ENTITY_NPC:
            /*
             * NPC-Kollision
             *
             * Aktuell passiert nichts.
             * Hier könnte man später ein Dialog-System einbauen:
             *
             * - Dialog-Text basierend auf NPC-Typ anzeigen
             * - Quest-System
             * - Händler-Interface
             */
            break;
    }
}
