/**
 * @file entity_loader.h
 * @brief Laedt Entities aus einer Textdatei
 */

#ifndef ENTITY_LOADER_H
#define ENTITY_LOADER_H

#include <stdbool.h>
#include "list.h"

/**
 * @brief Lädt alle Entities aus einer Textdatei in die Liste
 * @param entities Adresse des Listenkopfs (die Liste wächst)
 * @param filename Pfad zur Datei, z.B. "data/entities.txt"
 * @return true, wenn die Datei geöffnet werden konnte
 */
bool load_entities(Node **entities, const char *filename);

#endif /* ENTITY_LOADER_H */
