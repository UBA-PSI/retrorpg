/**
 * @file dialog.c
 * @brief Dialog-System Implementierung
 *
 * Verwaltet NPC-Dialoge und das Inventory-System.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "dialog.h"
#include "list.h"
#include "audio.h"

/* Globaler Dialog-Zustand */
DialogState current_dialog = {0};

/*
 * =============================================================================
 * DIALOG-FUNKTIONEN
 * =============================================================================
 */

void dialog_init(void)
{
    current_dialog.active = false;
    current_dialog.text[0] = '\0';
    current_dialog.speaker[0] = '\0';
}

void dialog_show(const char *speaker, const char *text)
{
    current_dialog.active = true;
    strncpy(current_dialog.speaker, speaker, sizeof(current_dialog.speaker) - 1);
    current_dialog.speaker[sizeof(current_dialog.speaker) - 1] = '\0';
    strncpy(current_dialog.text, text, DIALOG_MAX_LENGTH - 1);
    current_dialog.text[DIALOG_MAX_LENGTH - 1] = '\0';
}

void dialog_close(void)
{
    current_dialog.active = false;
    current_dialog.text[0] = '\0';
    current_dialog.speaker[0] = '\0';
}

bool dialog_is_active(void)
{
    return current_dialog.active;
}

/*
 * =============================================================================
 * INVENTORY-FUNKTIONEN
 * =============================================================================
 */

bool player_has_item(Player *player, const char *item_name)
{
    if (item_name == NULL || item_name[0] == '\0') return true;  /* Kein Item benötigt */

    Node *curr = player->inventory;
    while (curr != NULL)
    {
        InventoryItem *item = (InventoryItem *)curr->data;
        if (strcmp(item->name, item_name) == 0)
        {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

void player_add_item(Player *player, const char *item_name)
{
    if (item_name == NULL || item_name[0] == '\0') return;

    /* Neues Item erstellen */
    InventoryItem *item = malloc(sizeof(InventoryItem));
    if (item == NULL) return;

    strncpy(item->name, item_name, sizeof(item->name) - 1);
    item->name[sizeof(item->name) - 1] = '\0';

    /* Zur LinkedList hinzufügen */
    add_to_list(&player->inventory, item);

    printf("Inventory: %s hinzugefuegt\n", item_name);
}

bool player_remove_item(Player *player, const char *item_name)
{
    if (item_name == NULL || item_name[0] == '\0') return false;

    Node *curr = player->inventory;
    while (curr != NULL)
    {
        InventoryItem *item = (InventoryItem *)curr->data;
        if (strcmp(item->name, item_name) == 0)
        {
            delete_from_list(&player->inventory, item);
            free(item);
            printf("Inventory: %s entfernt\n", item_name);
            return true;
        }
        curr = curr->next;
    }
    return false;
}

void player_free_inventory(Player *player)
{
    /* Erst die Daten (jedes InventoryItem), solange die Nodes noch da sind */
    Node *curr = player->inventory;
    while (curr != NULL)
    {
        free(curr->data);
        curr = curr->next;
    }

    /* Dann die Nodes; danach ist player->inventory NULL */
    free_list(&player->inventory);
}

/*
 * =============================================================================
 * NPC-INTERAKTION
 * =============================================================================
 */

bool dialog_interact_npc(Entity *npc, Player *player)
{
    if (npc == NULL || npc->type != ENTITY_NPC) return false;

    /* Dialog schon aktiv? Dann ignorieren */
    if (dialog_is_active()) return false;

    bool quest_finished = false;

    /* Verlangt der NPC ein Item? Nur beim ersten Mal: danach hat er es schon bekommen */
    if (npc->requires_item[0] != '\0' && !npc->has_talked)
    {
        if (!player_has_item(player, npc->requires_item))
        {
            /* Spieler hat das benötigte Item nicht */
            char msg[256];
            /* snprintf schreibt in das Array msg und schneidet bei sizeof(msg) ab (siehe audio.c) */
            snprintf(msg, sizeof(msg), "Bring mir erst: %s", npc->requires_item);
            /* Name, falls vorhanden, sonst der Sprite-Name (a ? b : c, siehe entity.c) */
            const char *speaker = (npc->name[0] != '\0') ? npc->name : npc->sprite;
            dialog_show(speaker, msg);
            return false;
        }
        else
        {
            /* Item verbrauchen */
            player_remove_item(player, npc->requires_item);
            audio_play_sfx("pickup");
        }
    }

    /* Item geben (falls vorhanden) */
    if (npc->gives_item[0] != '\0' && !npc->has_talked)
    {
        player_add_item(player, npc->gives_item);
        audio_play_sfx("pickup");
    }

    /* Dialog anzeigen */
    char full_dialog[512];
    if (npc->next_npc[0] != '\0')
    {
        snprintf(full_dialog, sizeof(full_dialog), "%s (Sprich mit: %s)",
                 npc->dialog, npc->next_npc);
    }
    else
    {
        strncpy(full_dialog, npc->dialog, sizeof(full_dialog) - 1);
        full_dialog[sizeof(full_dialog) - 1] = '\0';

        /* Kein next_npc und requires_item war gesetzt = Quest-Ende! */
        if (npc->requires_item[0] != '\0' && !npc->has_talked)
        {
            quest_finished = true;
        }
    }

    /* Name verwenden (falls gesetzt), sonst sprite */
    const char *speaker = (npc->name[0] != '\0') ? npc->name : npc->sprite;
    dialog_show(speaker, full_dialog);
    npc->has_talked = true;

    return quest_finished;
}
