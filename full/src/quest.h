/**
 * @file quest.h
 * @brief Quest-System - Initialisiert NPC-Dialoge
 *
 * Dieses Modul setzt die Dialoge und Quest-Logik für die NPCs.
 * Die Geschichte: "Das Geheimnis des alten Waldes"
 */

#ifndef QUEST_H
#define QUEST_H

#include "list.h"

/**
 * @brief Initialisiert die Quest-Dialoge für alle NPCs
 *
 * Sucht NPCs nach Sprite-Namen und setzt ihre Dialoge.
 * Muss nach dem Laden der Entities aufgerufen werden.
 *
 * @param entities Die Entity-Liste
 */
void quest_init(Node *entities);

#endif /* QUEST_H */
