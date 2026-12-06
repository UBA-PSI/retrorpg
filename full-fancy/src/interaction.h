/**
 * @file interaction.h
 * @brief Spieler-Entity-Interaktionen (Items, Gegner, Schwerthieb)
 */

#ifndef INTERACTION_H
#define INTERACTION_H

#include "list.h"
#include "map.h"
#include "player.h"

/** Prüft, ob der Spieler auf einer Entity steht (Item einsammeln, Gegner: kostet ein Leben). Kann die Liste ändern. */
void check_player_collision(Player *player, Map *map, Node **entities, Node **particles);

/** Schwerthieb auf das Feld vor dem Spieler. Kann die Liste ändern. */
void player_attack(Player *player, Map *map, Node **entities, Node **particles);

#endif /* INTERACTION_H */
