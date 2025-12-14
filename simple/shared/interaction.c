/**
 * @file interaction.c
 * @brief Spieler-Entity-Interaktionen (Items, Gegner)
 *
 * Diese Datei implementiert die Interaktion zwischen Spieler und Entities:
 * - Items einsammeln (Schwert gibt Kampffaehigkeit)
 * - Gegner-Kollision (mit Schwert: Gegner besiegen, ohne: Game Over)
 * - NPCs: keine Interaktion (kann durchlaufen werden)
 */

#include <string.h>
#include "entity.h"
#include "list.h"
#include "player.h"
#include "audio.h"

/**
 * Findet eine Entity an der angegebenen Position.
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

        if (e->x == x && e->y == y)
        {
            return e;
        }

        curr = curr->next;
    }

    return NULL;
}

/**
 * Prueft und handhabt Spieler-Entity-Kollisionen.
 *
 * Diese Funktion wird nach jeder Spielerbewegung aufgerufen.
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
 * - Nichts (NPCs kann man durchlaufen)
 *
 * @param player Pointer auf den Spieler
 * @param entities Pointer auf den Listenhead-Pointer
 */
void check_player_collision(Player *player, Node **entities)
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
             */
            if (strstr(e->sprite, "sword") != NULL)
            {
                /* Schwert gefunden! */
                player->has_sword = true;
                audio_play_sfx("pickup");
            }

            /*
             * Item aus der Liste entfernen
             *
             * WICHTIG: Reihenfolge beachten!
             * 1. Aus Liste entfernen (delete_from_list)
             * 2. Speicher freigeben (free_entity)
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
                player->kills++;
                delete_from_list(entities, e);
                free_entity(e);
            }
            else
            {
                /*
                 * Spieler hat kein Schwert: GAME OVER
                 */
                audio_play_sfx("hit");
                player->alive = false;
            }
            break;

        case ENTITY_NPC:
            /*
             * NPC-Kollision: Nichts tun
             * NPCs kann man einfach durchlaufen.
             */
            break;
    }
}
