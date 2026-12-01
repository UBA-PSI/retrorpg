/**
 * @file dialog.h
 * @brief Dialog-System für NPC-Interaktionen
 *
 * Ermöglicht es, Dialoge anzuzeigen wenn der Spieler mit NPCs interagiert.
 * NPCs können:
 * - Einen Dialog-Text anzeigen
 * - Einen Hinweis auf den nächsten NPC geben
 * - Ein Item verlangen bevor sie weiterreden
 * - Ein Item geben
 */

#ifndef DIALOG_H
#define DIALOG_H

#include <stdbool.h>
#include "entity.h"
#include "player.h"

/** Maximale Länge eines Dialog-Textes */
#define DIALOG_MAX_LENGTH 256

/** Wie lange ein Dialog angezeigt wird (in Frames, 60 FPS) */
#define DIALOG_DISPLAY_TIME 180

/**
 * @brief Dialog-Zustand
 */
typedef struct {
    bool active;                    /* Dialog aktiv? */
    char text[DIALOG_MAX_LENGTH];   /* Aktueller Text */
    char speaker[32];               /* Name des Sprechers */
    int timer;                      /* Countdown bis Dialog verschwindet */
} DialogState;

/**
 * @brief Globaler Dialog-Zustand (extern definiert in dialog.c)
 */
extern DialogState current_dialog;

/**
 * @brief Initialisiert das Dialog-System
 */
void dialog_init(void);

/**
 * @brief Zeigt einen Dialog an
 *
 * @param speaker Name des Sprechers (NPC-Name)
 * @param text Dialog-Text
 */
void dialog_show(const char *speaker, const char *text);

/**
 * @brief Aktualisiert den Dialog-Timer
 *
 * Muss jeden Frame aufgerufen werden.
 */
void dialog_update(void);

/**
 * @brief Schließt den Dialog sofort
 */
void dialog_close(void);

/**
 * @brief Prüft ob ein Dialog aktiv ist
 *
 * @return true wenn ein Dialog angezeigt wird
 */
bool dialog_is_active(void);

/**
 * @brief Interagiert mit einem NPC
 *
 * Prüft ob der Spieler die Voraussetzungen erfüllt (Item im Inventory),
 * zeigt den Dialog an, und gibt ggf. ein Item.
 *
 * @param npc Der NPC mit dem interagiert wird
 * @param player Der Spieler
 * @return true, wenn dieses Gespräch die Quest abgeschlossen hat
 *         (in allen anderen Fällen false)
 */
bool dialog_interact_npc(Entity *npc, Player *player);

/**
 * @brief Ein Gegenstand im Inventar
 *
 * Das Inventar ist eine verkettete Liste (player->inventory).
 * In jedem Node zeigt data auf ein InventoryItem.
 */
typedef struct {
    char name[32];  /**< Name des Items, z.B. "Schluessel" */
} InventoryItem;

/**
 * @brief Prüft ob der Spieler ein Item im Inventory hat
 *
 * @param player Der Spieler
 * @param item_name Name des Items
 * @return true wenn das Item im Inventory ist
 */
bool player_has_item(Player *player, const char *item_name);

/**
 * @brief Fügt ein Item zum Inventory hinzu
 *
 * @param player Der Spieler
 * @param item_name Name des Items
 */
void player_add_item(Player *player, const char *item_name);

/**
 * @brief Entfernt ein Item aus dem Inventory
 *
 * @param player Der Spieler
 * @param item_name Name des Items
 * @return true wenn das Item entfernt wurde
 */
bool player_remove_item(Player *player, const char *item_name);

/**
 * @brief Gibt das ganze Inventar frei (alle Items und alle Nodes)
 *
 * Gleiches Muster wie bei den Entities: erst die Daten, dann die Nodes.
 * Danach ist player->inventory wieder NULL (leere Liste).
 */
void player_free_inventory(Player *player);

#endif /* DIALOG_H */
