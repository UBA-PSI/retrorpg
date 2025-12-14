/**
 * @file quest.c
 * @brief Quest-System - Die Geschichte des alten Waldes
 *
 * Initialisiert alle NPC-Dialoge für die Quest.
 */

#include <string.h>
#include "quest.h"
#include "entity.h"

/**
 * Findet einen NPC anhand seines Sprite-Namens
 */
static Entity* find_npc_by_sprite(Node *entities, const char *sprite)
{
    Node *curr = entities;
    while (curr != NULL)
    {
        Entity *e = (Entity *)curr->data;
        if (e->type == ENTITY_NPC && strstr(e->sprite, sprite) != NULL)
        {
            return e;
        }
        curr = curr->next;
    }
    return NULL;
}

void quest_init(Node *entities)
{
    Entity *npc;

    /* =========================================================
     * NPC 1: Der alte Mann
     * =========================================================
     * Startpunkt der Quest. Erzählt von einer Legende.
     */
    npc = find_npc_by_sprite(entities, "npc1");
    if (npc != NULL)
    {
        strncpy(npc->name, "Aldric der Weise", 31);
        npc->name[31] = '\0';
        strncpy(npc->dialog,
            "Willkommen, Reisender! Eine alte Legende besagt, "
            "dass ein maechtiges Amulett in diesem Wald verborgen liegt...",
            255);
        npc->dialog[255] = '\0';
        strncpy(npc->next_npc, "Mira", 31);
        npc->next_npc[31] = '\0';
    }

    /* =========================================================
     * NPC 2: Die Händlerin
     * =========================================================
     * Gibt dem Spieler einen Schlüssel.
     */
    npc = find_npc_by_sprite(entities, "npc2");
    if (npc != NULL)
    {
        strncpy(npc->name, "Mira die Haendlerin", 31);
        npc->name[31] = '\0';
        strncpy(npc->dialog,
            "Ah, du suchst das Amulett? Hier, nimm diesen "
            "alten Schluessel. Der Gelehrte im Osten weiss mehr.",
            255);
        npc->dialog[255] = '\0';
        strncpy(npc->gives_item, "Schluessel", 31);
        npc->gives_item[31] = '\0';
        strncpy(npc->next_npc, "Balthus", 31);
        npc->next_npc[31] = '\0';
    }

    /* =========================================================
     * NPC 3: Der Gelehrte
     * =========================================================
     * Braucht den Schlüssel, gibt das Amulett.
     */
    npc = find_npc_by_sprite(entities, "npc3");
    if (npc != NULL)
    {
        strncpy(npc->name, "Balthus der Gelehrte", 31);
        npc->name[31] = '\0';
        strncpy(npc->dialog,
            "Mit diesem Schluessel kann ich die alte Truhe oeffnen! "
            "Hier ist das Amulett. Geh nach SUEDEN zur weisen Frau beim See!",
            255);
        npc->dialog[255] = '\0';
        strncpy(npc->requires_item, "Schluessel", 31);
        npc->requires_item[31] = '\0';
        strncpy(npc->gives_item, "Amulett", 31);
        npc->gives_item[31] = '\0';
        strncpy(npc->next_npc, "Elara (im Sueden)", 31);
        npc->next_npc[31] = '\0';
    }

    /* =========================================================
     * NPC 4: Die weise Frau
     * =========================================================
     * Ende der Quest. Braucht das Amulett.
     */
    npc = find_npc_by_sprite(entities, "npc4");
    if (npc != NULL)
    {
        strncpy(npc->name, "Elara die Weise", 31);
        npc->name[31] = '\0';
        strncpy(npc->dialog,
            "Das Amulett! Damit ist die Prophezeiung erfuellt. "
            "Du hast den alten Wald von seinem Fluch befreit. Danke, Held!",
            255);
        npc->dialog[255] = '\0';
        strncpy(npc->requires_item, "Amulett", 31);
        npc->requires_item[31] = '\0';
        /* Kein next_npc - Ende der Quest */
    }
}
