/**
 * @file entity_loader.c
 * @brief Laedt Entities aus einer Datei
 *
 * Diese Datei zeigt, wie die generische Liste praktisch verwendet wird.
 * Die Entities werden aus einer einfachen Textdatei geladen.
 *
 * DATEIFORMAT:
 * # Kommentarzeile (wird ignoriert)
 * TYPE X Y SPRITE
 *
 * Beispiel:
 *   # NPCs
 *   NPC 10 5 villager
 *
 *   # Gegner
 *   ENEMY 15 8 slime
 *
 *   # Items
 *   ITEM 12 7 sword
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "entity.h"
#include "list.h"

/**
 * Konvertiert einen String in einen EntityType.
 *
 * @param str Der String aus der Datei
 * @return Der entsprechende EntityType
 */
static EntityType parse_type(const char *str)
{
    if (strcmp(str, "NPC") == 0)
    {
        return ENTITY_NPC;
    }
    if (strcmp(str, "ENEMY") == 0)
    {
        return ENTITY_ENEMY;
    }
    if (strcmp(str, "ITEM") == 0)
    {
        return ENTITY_ITEM;
    }

    /* Fallback: Unbekannter Typ wird zu NPC */
    return ENTITY_NPC;
}

/**
 * Laedt Entities aus einer Textdatei.
 *
 * WICHTIG: Hier sieht man die Verwendung von create_entity()
 * und add_to_list() - die im Live-Coding implementiert werden!
 *
 * @param entities Pointer auf den Listenhead-Pointer
 * @param filename Pfad zur Entity-Datei
 * @return true bei Erfolg, false bei Fehler
 */
bool load_entities(Node **entities, const char *filename)
{
    /* Datei oeffnen */
    FILE *file = fopen(filename, "r");

    if (file == NULL)
    {
        printf("Hinweis: Entity-Datei nicht gefunden: %s\n", filename);
        return false;
    }

    /* Zaehler fuer geladene Entities */
    int count = 0;

    /* Puffer fuer eine Zeile */
    char line[256];

    /* Zeile fuer Zeile lesen */
    while (fgets(line, sizeof(line), file) != NULL)
    {
        /* Kommentarzeilen ueberspringen */
        if (line[0] == '#')
        {
            continue;
        }

        /* Leerzeilen ueberspringen */
        if (line[0] == '\n' || line[0] == '\r')
        {
            continue;
        }

        /* Variablen fuer geparste Werte */
        char type_str[32];
        int x, y;
        char sprite[32];

        /*
         * Zeile parsen mit sscanf()
         *
         * Das Format "%31s %d %d %31s" bedeutet:
         * - %31s: String mit max 31 Zeichen (fuer type_str)
         * - %d: Integer (fuer x)
         * - %d: Integer (fuer y)
         * - %31s: String mit max 31 Zeichen (fuer sprite)
         */
        int parsed = sscanf(line, "%31s %d %d %31s", type_str, &x, &y, sprite);

        /* Alle 4 Felder erfolgreich geparst? */
        if (parsed == 4)
        {
            /* String in EntityType umwandeln */
            EntityType type = parse_type(type_str);

            /*
             * Entity erstellen (auf dem Heap!)
             *
             * WICHTIG: create_entity() gibt einen POINTER zurueck.
             */
            Entity *e = create_entity(x, y, type, sprite);

            if (e != NULL)
            {
                /*
                 * Entity zur Liste hinzufuegen
                 */
                add_to_list(entities, e);
                count++;
            }
        }
    }

    /* Datei schliessen */
    fclose(file);

    printf("Entities geladen: %d\n", count);

    return true;
}
