/**
 * @file enemy_ai.h
 * @brief Gegner-KI: Verhaltens-Funktionen und ihre Verwaltung
 *
 * Jede Verhaltens-Funktion hat dieselbe Signatur (siehe Behavior in entity.h).
 * Dadurch kann eine Entity einen Pointer auf irgendeine davon speichern.
 */

#ifndef ENEMY_AI_H
#define ENEMY_AI_H

#include "entity.h"
#include "list.h"
#include "map.h"

/* Die drei Verhaltensweisen - alle mit der Behavior-Signatur */
void behavior_wander(Entity *self, Map *map, int player_x, int player_y);
void behavior_chase(Entity *self, Map *map, int player_x, int player_y);
void behavior_patrol(Entity *self, Map *map, int player_x, int player_y);

/**
 * Sucht zu einem Namen aus entities.txt ("wander", "chase", "patrol")
 * die passende Funktion heraus.
 *
 * @return Funktionspointer, bei unbekanntem Namen behavior_wander
 */
Behavior behavior_from_name(const char *name);

/**
 * Laesst alle Gegner in der Liste ihr Verhalten ausfuehren.
 * Wird jeden Frame aufgerufen.
 */
void update_enemies(Node *entities, Map *map, int player_x, int player_y);

#endif /* ENEMY_AI_H */
