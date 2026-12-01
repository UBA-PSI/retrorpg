/**
 * @file entity_loader.c
 * @brief Laedt Entities aus einer Datei
 *
 * Diese Datei zeigt, wie die generische Liste praktisch verwendet wird.
 * Die Entities werden aus einer einfachen Textdatei geladen,
 * aehnlich wie die Map.
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "entity.h"
#include "list.h"
#include "enemy_ai.h"
/* eigener Header: der Compiler prüft, dass Prototyp und Funktion zusammenpassen */
#include "entity_loader.h"

/**
 * Konvertiert einen String in einen EntityType.
 *
 * Die Datei enthält lesbare Namen wie "NPC", "ENEMY", "ITEM".
 * Diese Funktion wandelt sie in den entsprechenden Enum-Wert um.
 *
 * @param str Der String aus der Datei
 * @return Der entsprechende EntityType
 */
static EntityType parse_type(const char *str)  /* static: nur in dieser Datei sichtbar, siehe map.c */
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
 * Lädt Entities aus einer Textdatei.
 *
 * DATEIFORMAT:
 * ------------
 * # Kommentarzeile (wird ignoriert)
 * TYPE X Y SPRITE [VERHALTEN]
 *
 * VERHALTEN ist optional und nur fuer Gegner gedacht:
 * wander, chase oder patrol (ohne Angabe: wander).
 *
 * Beispiel:
 *   # NPCs
 *   NPC 10 5 villager
 *
 *   # Gegner
 *   ENEMY 15 8 slime wander
 *   ENEMY 20 9 bat chase
 *
 *   # Items
 *   ITEM 12 7 sword
 *   ITEM 25 10 chest
 *
 * ABLAUF:
 * 1. Datei öffnen
 * 2. Zeile für Zeile lesen
 * 3. Kommentare und Leerzeilen überspringen
 * 4. Zeile parsen (TYPE X Y SPRITE)
 * 5. Entity erstellen und zur Liste hinzufügen
 *
 * Hier sieht man die Verwendung von create_entity() und add_to_list().
 *
 * @param entities Pointer auf den Listenhead-Pointer
 * @param filename Pfad zur Entity-Datei
 * @return true bei Erfolg, false bei Fehler
 */
bool load_entities(Node **entities, const char *filename)
{
    /* Datei öffnen */
    FILE *file = fopen(filename, "r");

    if (file == NULL)
    {
        /* Datei nicht gefunden - kein Fehler, einfach keine Entities */
        printf("Hinweis: Entity-Datei nicht gefunden: %s\n", filename);
        return false;
    }

    /* Zähler für geladene Entities (für Debug-Ausgabe) */
    int count = 0;

    /* Puffer für eine Zeile */
    char line[256];

    /* Zeile für Zeile lesen */
    /* WALK-BEGIN: load-loop */
    while (fgets(line, sizeof(line), file) != NULL)
    {
        /* Kommentarzeilen überspringen (beginnen mit #) */
        if (line[0] == '#')
        {
            continue;
        }

        /* Leerzeilen überspringen */
        if (line[0] == '\n' || line[0] == '\r')
        {
            continue;
        }

        /* WALK-BEGIN: parse-line */
        /* Variablen für geparste Werte */
        char type_str[32];
        int x, y;
        char sprite[32];
        char behavior_name[32] = "wander";  /* Standard, falls nichts angegeben */

        /*
         * Zeile parsen mit sscanf()
         *
         * sscanf() liest formatierte Daten aus einem String.
         * Das Format "%31s %d %d %31s %31s" bedeutet:
         * - %31s: String mit max 31 Zeichen (für type_str)
         * - %d: Integer (für x)
         * - %d: Integer (für y)
         * - %31s: String mit max 31 Zeichen (für sprite)
         * - %31s: String mit max 31 Zeichen (für behavior_name, optional)
         *
         * Die Rückgabe ist die Anzahl erfolgreich geparster Felder:
         * 4 ohne Verhalten, 5 mit Verhalten.
         */
        int parsed = sscanf(line, "%31s %d %d %31s %31s",
                            type_str, &x, &y, sprite, behavior_name);

        /* Mindestens die ersten 4 Felder erfolgreich geparst? */
        if (parsed >= 4)
        /* WALK-END: parse-line */
        {
            /* String in EntityType umwandeln */
            EntityType type = parse_type(type_str);

            /*
             * Entity erstellen (auf dem Heap!)
             *
             * WICHTIG: create_entity() gibt einen POINTER zurück.
             * Dieser Pointer zeigt auf Speicher, der mit malloc()
             * allokiert wurde und bis zum free() existiert.
             */
            Entity *e = create_entity(x, y, type, sprite);

            if (e != NULL)
            {
                /*
                 * Gegner bekommen ein Verhalten.
                 *
                 * behavior_from_name() liefert einen FUNKTIONSPOINTER,
                 * den wir im Struct speichern. Aufgerufen wird die
                 * Funktion erst spaeter, in update_enemies().
                 */
                if (type == ENTITY_ENEMY)
                {
                    e->behavior = behavior_from_name(behavior_name);
                }

                /*
                 * Entity zur Liste hinzufügen
                 *
                 * add_to_list() bekommt:
                 * - entities: die Adresse des Listenkopfs. entities ist hier
                 *   schon ein Node ** (Parameter von load_entities), deshalb
                 *   steht kein & davor. Der Aufrufer schreibt &game->entities.
                 * - e: Pointer auf die Daten (unsere Entity)
                 *
                 * Jede neue Entity kommt VORNE in die Liste. Die Liste hat
                 * deshalb die umgekehrte Reihenfolge der Datei.
                 */
                add_to_list(entities, e);
                count++;
            }
        }
        /* Zeilen mit weniger als 4 Feldern werden ignoriert */
    }
    /* WALK-END: load-loop */

    /* Datei schließen */
    fclose(file);

    printf("Entities geladen: %d\n", count);

    return true;
}
