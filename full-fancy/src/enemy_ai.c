/**
 * @file enemy_ai.c
 * @brief Gegner-KI mit Funktionspointern
 *
 * Jeder Gegner hat ein eigenes Verhalten. Das Verhalten ist eine Funktion,
 * und die Entity speichert einen POINTER auf diese Funktion (e->behavior).
 *
 *   Entity "slime"    ->  behavior = behavior_wander
 *   Entity "bat"      ->  behavior = behavior_chase
 *   Entity "pumpkin"  ->  behavior = behavior_patrol
 *
 * update_enemies() muss die Verhaltensweisen nicht kennen. Es ruft einfach
 * die Funktion auf, auf die der Pointer zeigt:
 *
 *   e->behavior(e, map, player_x, player_y);
 *
 * Ein neues Verhalten hinzufuegen heisst also nur:
 *   1. Funktion mit der Behavior-Signatur schreiben
 *   2. Eintrag in behavior_table[] ergaenzen
 *   3. Namen in data/entities.txt benutzen
 * update_enemies() bleibt unveraendert.
 */

#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "enemy_ai.h"

/** Frames zwischen zwei Gegner-Schritten (hoeher = langsamer) */
#define ENEMY_MOVE_DELAY 24

/** Ab dieser Entfernung (in Tiles) bemerkt ein Verfolger den Spieler */
#define CHASE_RADIUS 6

/** Flag ob Zufallsgenerator initialisiert wurde */
static bool rand_initialized = false;

/**
 * Initialisiert den Zufallsgenerator (einmalig).
 *
 * time(NULL) gibt die aktuelle Zeit als Seed.
 * Das sorgt dafuer, dass die Zufallszahlen bei jedem
 * Programmstart anders sind.
 */
static void init_random(void)
{
    if (!rand_initialized)
    {
        srand(time(NULL));
        rand_initialized = true;
    }
}

/**
 * Versucht, eine Entity um (dx, dy) zu bewegen.
 *
 * Gegner duerfen nur auf freie Tiles gehen (genau wie der Spieler).
 *
 * @return true wenn der Schritt geklappt hat, false wenn blockiert
 */
static bool try_step(Entity *e, Map *map, int dx, int dy)
{
    int new_x = e->x + dx;
    int new_y = e->y + dy;

    if (map_is_solid(map, new_x, new_y))
    {
        return false;
    }

    e->x = new_x;
    e->y = new_y;
    return true;
}

/**
 * Liefert das Vorzeichen einer Zahl: +1, -1 oder 0.
 * Damit wird aus einem Abstand (z.B. -4) eine Schrittrichtung (-1).
 */
static int sign_of(int value)
{
    if (value > 0) return 1;
    if (value < 0) return -1;
    return 0;
}

/* ============================================================================
 * DIE VERHALTENSWEISEN
 * ============================================================================
 *
 * Alle drei Funktionen haben dieselbe Signatur:
 *   void name(Entity *self, Map *map, int player_x, int player_y)
 *
 * Nicht jede Funktion braucht alle Parameter. Damit der Compiler nicht
 * warnt, schreiben wir (void)parameter; fuer unbenutzte Parameter.
 */

/**
 * WANDER: Einen Schritt in eine zufaellige Richtung.
 *
 * rand() % 4 liefert 0, 1, 2 oder 3 - eine der vier Richtungen.
 * Ist das Ziel blockiert, bleibt der Gegner stehen und probiert
 * beim naechsten Mal eine neue Richtung.
 */
void behavior_wander(Entity *self, Map *map, int player_x, int player_y)
{
    (void)player_x;  /* Wanderer interessieren sich nicht fuer den Spieler */
    (void)player_y;

    int dx = 0;
    int dy = 0;

    switch (rand() % 4)
    {
        case 0: dy = -1; break;  /* hoch */
        case 1: dy = 1;  break;  /* runter */
        case 2: dx = -1; break;  /* links */
        case 3: dx = 1;  break;  /* rechts */
    }

    try_step(self, map, dx, dy);
}

/**
 * CHASE: Auf den Spieler zulaufen, wenn er nah genug ist.
 *
 * IDEE:
 *   Abstand in x und y ausrechnen. In die Richtung gehen, in der der
 *   Abstand groesser ist. Ist dort eine Wand, die andere Richtung probieren.
 *
 *   Beispiel: Gegner bei (10, 5), Spieler bei (14, 6)
 *             diff_x = 4, diff_y = 1  ->  erst nach rechts gehen
 *
 * Ist der Spieler weiter weg als CHASE_RADIUS, wandert der Gegner
 * einfach zufaellig herum. Eine Funktion darf also eine andere
 * Verhaltens-Funktion aufrufen.
 */
void behavior_chase(Entity *self, Map *map, int player_x, int player_y)
{
    int diff_x = player_x - self->x;
    int diff_y = player_y - self->y;

    /* abs() liefert den Betrag: abs(-4) == 4 */
    int distance = abs(diff_x) + abs(diff_y);

    if (distance > CHASE_RADIUS)
    {
        behavior_wander(self, map, player_x, player_y);
        return;
    }

    /* Schrittrichtung: -1, 0 oder +1 (das Vorzeichen des Abstands) */
    int step_x = sign_of(diff_x);
    int step_y = sign_of(diff_y);

    if (abs(diff_x) >= abs(diff_y))
    {
        /* Horizontal ist der Abstand groesser: erst x, sonst y */
        if (!try_step(self, map, step_x, 0))
        {
            try_step(self, map, 0, step_y);
        }
    }
    else
    {
        /* Vertikal ist der Abstand groesser: erst y, sonst x */
        if (!try_step(self, map, 0, step_y))
        {
            try_step(self, map, step_x, 0);
        }
    }
}

/**
 * PATROL: Geradeaus nach links/rechts laufen, an Hindernissen umdrehen.
 *
 * Die aktuelle Laufrichtung steht in self->patrol_dx (+1 = rechts,
 * -1 = links). Das Verhalten braucht also ein kleines "Gedaechtnis",
 * und das liegt im Struct der Entity.
 */
void behavior_patrol(Entity *self, Map *map, int player_x, int player_y)
{
    (void)player_x;
    (void)player_y;

    if (!try_step(self, map, self->patrol_dx, 0))
    {
        /* Blockiert: Richtung umdrehen (+1 wird -1, -1 wird +1) */
        self->patrol_dx = -self->patrol_dx;
    }
}

/* ============================================================================
 * NAME -> FUNKTION
 * ============================================================================
 *
 * Eine Tabelle, die Namen (Strings aus entities.txt) mit Funktionen
 * verbindet. Jeder Eintrag ist ein kleines Struct aus Name und
 * Funktionspointer.
 *
 * Beachte: Rechts steht "behavior_wander" OHNE Klammern. Das ist nicht der
 * Aufruf der Funktion, sondern ihre ADRESSE.
 */

/* WALK-BEGIN: behavior-table */
typedef struct {
    const char *name;
    Behavior function;
} BehaviorEntry;

static const BehaviorEntry behavior_table[] = {
    { "wander", behavior_wander },
    { "chase",  behavior_chase  },
    { "patrol", behavior_patrol },
};
/* WALK-END: behavior-table */

/* Anzahl der Eintraege: Groesse des Arrays / Groesse eines Eintrags */
#define BEHAVIOR_COUNT (sizeof(behavior_table) / sizeof(behavior_table[0]))

Behavior behavior_from_name(const char *name)
{
    for (size_t i = 0; i < BEHAVIOR_COUNT; i++)
    {
        if (strcmp(behavior_table[i].name, name) == 0)
        {
            return behavior_table[i].function;
        }
    }

    /* Unbekannter Name: Standardverhalten */
    return behavior_wander;
}

/* ============================================================================
 * ALLE GEGNER AKTUALISIEREN
 * ============================================================================ */

/**
 * Laesst jeden Gegner sein Verhalten ausfuehren.
 *
 * Diese Funktion wird jeden Frame aufgerufen. Damit Gegner nicht
 * 60 Schritte pro Sekunde machen, zaehlt jeder Gegner einen Timer hoch
 * und handelt nur alle ENEMY_MOVE_DELAY Frames.
 *
 * Der spannende Teil ist eine einzige Zeile:
 *
 *   e->behavior(e, map, player_x, player_y);
 *
 * Hier wird die Funktion aufgerufen, auf die e->behavior zeigt.
 * Welche das ist, haengt von der Entity ab - und wurde beim Laden
 * aus entities.txt festgelegt.
 */
void update_enemies(Node *entities, Map *map, int player_x, int player_y)
{
    init_random();

    Node *curr = entities;
    while (curr != NULL)
    {
        Entity *e = (Entity *)curr->data;

        /* Getroffene Gegner sind kurz benommen: Timer runterzählen,
         * und solange er läuft, bewegen sie sich nicht */
        if (e->hit_timer > 0)
        {
            e->hit_timer--;
            curr = curr->next;
            continue;
        }

        /* Nur Gegner, und nur wenn sie ein Verhalten haben */
        if (e->type == ENTITY_ENEMY && e->behavior != NULL)
        {
            e->move_timer++;

            if (e->move_timer >= ENEMY_MOVE_DELAY)
            {
                e->move_timer = 0;

                /* Aufruf ueber den Funktionspointer */
                e->behavior(e, map, player_x, player_y);
            }
        }

        curr = curr->next;
    }
}
