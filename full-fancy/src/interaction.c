/**
 * @file interaction.c
 * @brief Spieler-Entity-Interaktionen (Items, Gegner, NPCs)
 *
 * Diese Datei implementiert die Interaktion zwischen Spieler und Entities:
 * - Items einsammeln (Schwert gibt Kampffaehigkeit)
 * - Gegner-Kontakt kostet ein Leben (Gegner besiegt nur der Schwerthieb)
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
/* eigener Header: der Compiler prüft, dass Prototyp und Funktion zusammenpassen */
#include "interaction.h"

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

/** Wie lange der Spieler nach einem Treffer unverwundbar ist (Frames; 60 sind etwa eine Sekunde) */
#define HURT_DURATION 60

/**
 * Stößt den Spieler ein Feld entgegen seiner Blickrichtung zurück.
 *
 * Er wird nur verschoben, wenn das Feld weder Wand noch Baum noch Wasser ist
 * (map_is_solid) und keine andere Entity dort steht.
 */
static void knock_back(Player *player, Map *map, Node *entities)
{
    /* Schritt entgegen der Blickrichtung */
    int dx = 0, dy = 0;
    switch (player->facing)
    {
        case DIR_UP:    dy = 1;  break;
        case DIR_DOWN:  dy = -1; break;
        case DIR_LEFT:  dx = 1;  break;
        case DIR_RIGHT: dx = -1; break;
    }

    int new_x = player->x + dx;
    int new_y = player->y + dy;

    if (!map_is_solid(map, new_x, new_y) && find_entity_at(entities, new_x, new_y) == NULL)
    {
        player->x = new_x;
        player->y = new_y;
    }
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
 * - Spieler verliert einen Lebenspunkt (hp) und ist kurz unverwundbar (hurt_timer)
 * - Spieler wird ein Feld zurückgestoßen, wenn dort frei ist
 * - hp == 0: Spieler stirbt (alive = false)
 * - Der Gegner bleibt in der Liste: Er wird nur im Schwerthieb entfernt (player_attack)
 *
 * NPC-KOLLISION:
 * - Kommt nicht vor: NPCs blockieren den Weg (is_npc_at in game.c)
 * - Gesprochen wird mit der Aktionstaste (dialog_interact_npc in dialog.c)
 *
 * @param player Pointer auf den Spieler
 * @param map Die Map (für den Rückstoß: ist das Feld frei?)
 * @param entities Pointer auf den Listenhead-Pointer (kann modifiziert werden!)
 * @param particles Pointer auf den Partikel-Listenhead (für Effekte)
 */
void check_player_collision(Player *player, Map *map, Node **entities, Node **particles)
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
        /* WALK-BEGIN: pickup */
        case ENTITY_ITEM:
            /*
             * ITEM einsammeln
             *
             * Wir prüfen den Sprite-Namen, um zu entscheiden, welches Item es ist.
             * Neu: strstr(a, b) sucht b in a und liefert NULL, wenn b nicht vorkommt.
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
             * 1. Aus der Liste aushängen (delete_from_list)
             * 2. Speicher freigeben (free_entity)
             *
             * Andersherum würde die Liste kurz auf freigegebenen Speicher
             * zeigen. Nach free_entity(e) fassen wir e nicht mehr an.
             */
            delete_from_list(entities, e);
            free_entity(e);
            break;
        /* WALK-END: pickup */

        /* WALK-BEGIN: enemy-contact */
        case ENTITY_ENEMY:
            /*
             * GEGNER-Kontakt: kostet ein Leben, aber nicht in jedem Frame.
             * Solange hurt_timer läuft, ist der Spieler unverwundbar.
             * Der Gegner selbst wird nur vom Schwerthieb verletzt (player_attack).
             */
            if (player->hurt_timer > 0)
            {
                break;
            }

            player->hp--;
            player->hurt_timer = HURT_DURATION;
            audio_play_sfx("hit");

            if (player->hp <= 0)
            {
                /*
                 * Keine Lebenspunkte mehr: GAME OVER
                 *
                 * Wir setzen nur alive auf false.
                 * Das Rendering und die Game-Loop prüfen diesen Wert
                 * und zeigen den Game-Over-Bildschirm.
                 */
                particles_explosion(particles, player->x, player->y);
                player->alive = false;
            }
            else
            {
                particles_hit(particles, player->x, player->y);
                knock_back(player, map, *entities);
            }
            break;
        /* WALK-END: enemy-contact */

        case ENTITY_NPC:
            /*
             * NPC: hier ist nichts zu tun. Der Spieler kann nicht auf dem
             * Feld eines NPCs stehen: game_update() prüft das vorher mit
             * is_npc_at() und dreht die Figur nur um. Gesprochen wird mit
             * der Aktionstaste (dialog_interact_npc in dialog.c). Der case
             * steht hier, damit der switch alle drei Entity-Typen nennt.
             */
            break;
    }
}

/* ============================================================================
 * SCHWERTHIEB
 * ============================================================================ */

/** Wie lange ein Schwerthieb dauert (Frames) */
#define ATTACK_DURATION 16

/** Wie lange ein getroffener Gegner blinkt und benommen ist (Frames) */
#define HIT_STUN_DURATION 20

/**
 * Der Spieler schlägt mit dem Schwert auf das Feld VOR sich.
 *
 * ABLAUF:
 * 1. Ohne Schwert, oder wenn gerade schon ein Hieb läuft: nichts tun
 * 2. attack_timer setzen (der Renderer zeichnet daraus den Schwung)
 * 3. Steht auf dem Feld vor dem Spieler ein Gegner?
 *    - hp um 1 verringern, Gegner blinkt (hit_timer)
 *    - Rückstoß: ein Feld weiter weg, falls dort frei ist
 *    - hp == 0: Gegner aus der Liste entfernen und freigeben
 *
 * @param player Der Spieler
 * @param map Die Map (für den Rückstoß: ist das Feld frei?)
 * @param entities Pointer auf den Listenhead (kann sich ändern!)
 * @param particles Pointer auf den Partikel-Listenhead
 */
void player_attack(Player *player, Map *map, Node **entities, Node **particles)
{
    if (!player->has_sword || player->attack_timer > 0)
    {
        return;
    }

    player->attack_timer = ATTACK_DURATION;

    /* Richtung, in die der Spieler schaut, als Schritt (dx, dy) */
    int dx = 0, dy = 0;
    switch (player->facing)
    {
        case DIR_UP:    dy = -1; break;
        case DIR_DOWN:  dy = 1;  break;
        case DIR_LEFT:  dx = -1; break;
        case DIR_RIGHT: dx = 1;  break;
    }

    Entity *e = find_entity_at(*entities, player->x + dx, player->y + dy);
    if (e == NULL || e->type != ENTITY_ENEMY)
    {
        return;  /* Ins Leere geschlagen */
    }

    /* Treffer! */
    e->hp--;
    e->hit_timer = HIT_STUN_DURATION;
    particles_hit(particles, e->x, e->y);
    audio_play_sfx("hit");

    /* Rückstoß: ein Feld in Schlagrichtung, wenn dort keine Wand ist */
    if (!map_is_solid(map, e->x + dx, e->y + dy))
    {
        e->x += dx;
        e->y += dy;
    }

    /* WALK-BEGIN: enemy-killed */
    /* Keine Lebenspunkte mehr: besiegt */
    if (e->hp <= 0)
    {
        audio_play_sfx("enemy_die");
        particles_explosion(particles, e->x, e->y);
        player->kills++;

        /* Wie beim Einsammeln: erst aus der Liste, dann freigeben */
        delete_from_list(entities, e);
        free_entity(e);
    }
    /* WALK-END: enemy-killed */
}
