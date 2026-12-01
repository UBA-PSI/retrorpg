/**
 * @file entity.c
 * @brief Entity-Erstellung und -Verwaltung
 *
 * Diese Datei implementiert die Entity-Funktionen.
 *
 * Konzepte:
 * - Heap-Allokation mit malloc()
 * - Warum Entity* statt Entity zurueckgeben
 * - strncpy() und warum man die '\0' selbst setzt
 */

#include <stdlib.h>
#include <string.h>
#include "entity.h"

/**
 * Erstellt eine neue Entity auf dem Heap.
 *
 * WARUM HEAP-ALLOKATION?
 * ----------------------
 * Wenn wir die Entity auf dem Stack erstellen würden:
 *
 *   Entity e;
 *   e.x = x;
 *   return e;  // Kopie wird zurückgegeben!
 *
 * Das funktioniert, aber:
 * - Bei jeder Rückgabe wird die ganze Struktur kopiert
 * - Wir können die Entity nicht in einer Liste speichern,
 *   die nur Pointer enthält
 *
 * Mit Heap-Allokation:
 * - Entity existiert bis wir free() aufrufen
 * - Wir können den Pointer in Listen speichern
 * - Kein Kopieren der ganzen Struktur
 *
 * @param x X-Position
 * @param y Y-Position
 * @param type Typ der Entity (NPC, ENEMY, ITEM)
 * @param sprite Name des Sprites (max 31 Zeichen)
 * @return Pointer auf neue Entity, oder NULL bei Fehler
 */
/* WALK-BEGIN: create-entity */
Entity* create_entity(int x, int y, EntityType type, const char *sprite)
{
    /*
     * Speicher auf dem Heap allokieren
     *
     * malloc() gibt einen void* zurück, den wir nicht casten müssen
     * (in C, im Gegensatz zu C++)
     *
     * sizeof(Entity) gibt die Größe der Struktur in Bytes
     */
    Entity *e = malloc(sizeof(Entity));

    /* Allokation fehlgeschlagen? (sehr selten, aber möglich) */
    if (e == NULL)
    {
        return NULL;
    }

    /* Felder initialisieren */
    e->x = x;
    e->y = y;
    e->type = type;

    /*
     * String kopieren mit strncpy()
     *
     * WARUM NICHT strcpy()?
     * - strcpy() kopiert bis zur '\0', ohne Längenbegrenzung
     * - Wenn sprite länger als 31 Zeichen ist -> Buffer Overflow!
     *
     * strncpy() kopiert höchstens n Zeichen. Ist die Quelle länger, fehlt
     * am Ende die '\0'. Deshalb n = Arraygröße - 1 und die '\0' selbst setzen.
     */
    strncpy(e->sprite, sprite, sizeof(e->sprite) - 1);
    e->sprite[sizeof(e->sprite) - 1] = '\0';  /* Sicherstellen dass String terminiert ist */

    /* Name erstmal gleich Sprite (wird später überschrieben) */
    strncpy(e->name, sprite, sizeof(e->name) - 1);
    e->name[sizeof(e->name) - 1] = '\0';

    /* Animations-/Bewegungs-Timer initialisieren */
    e->frame = 0;
    e->move_timer = 0;

    /* Dialog-System Felder initialisieren */
    e->dialog[0] = '\0';
    e->requires_item[0] = '\0';
    e->gives_item[0] = '\0';
    e->next_npc[0] = '\0';
    e->has_talked = false;

    /* Gegner-KI: noch kein Verhalten (wird beim Laden gesetzt) */
    e->behavior = NULL;
    e->patrol_dx = 1;

    /* Kampf: Gegner halten zwei Schwerthiebe aus.
     * Neu: (Bedingung) ? a : b ist ein Ausdruck mit Wert (daher rechts von =): a, wenn wahr, sonst b. */
    e->hp = (type == ENTITY_ENEMY) ? 2 : 1;
    e->hit_timer = 0;

    /* Zeichen-Position startet auf der echten Position */
    e->draw_x = x;
    e->draw_y = y;

    return e;
}
/* WALK-END: create-entity */

/**
 * Gibt den Speicher einer Entity frei.
 *
 * WARUM void* STATT Entity*?
 * --------------------------
 * Die generische Liste (list.h) speichert void* Pointer.
 * Wenn wir Entities aus der Liste freigeben, haben wir void* -
 * daher ist es praktisch, dass free_entity() direkt void* nimmt.
 *
 * @param entity Pointer auf die Entity (als void*)
 */
/* WALK-BEGIN: free-entity */
void free_entity(void *entity)
{
    /*
     * Einfach free() aufrufen.
     *
     * Der Cast zu Entity* ist hier nicht nötig, da free()
     * sowieso void* nimmt. Aber man könnte ihn für Klarheit hinzufügen:
     *
     *   free((Entity *)entity);
     *
     * NULL-Check ist optional, da free(NULL) in C erlaubt ist.
     */
    free(entity);
}
/* WALK-END: free-entity */
