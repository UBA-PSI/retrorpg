/*
 * Stufe 3: Viele Gegner als verkettete Liste.
 *
 * Bauen und starten:  make stufe3 && ./stufe3      (mit Speicherprüfung: make debug && ./stufe3_debug)
 * Steuerung: Pfeiltasten oder WASD, Leertaste schlägt zu (trifft Gegner in der Nähe), Eingabetaste startet.
 *
 * Alle zwei Sekunden kommt ein neuer Gegner dazu. Wo vorher ein einzelnes Rectangle stand,
 * hängt jetzt eine Liste: neue Gegner vorne einfügen (malloc), tote Gegner an genau einer Stelle
 * löschen (prev/curr, free), beim Beenden alles freigeben. Das sind die Muster aus Kapitel 4,
 * hier mit einem festen Typ statt void *, damit die Liste kurz bleibt.
 */
#include <stdbool.h>
#include <stdlib.h>
#include "raylib.h"

#define FENSTER_BREITE 800
#define FENSTER_HOEHE 450
#define FIGUR_GROESSE 32
#define TEMPO 4
#define GEGNER_TEMPO 1
#define GEGNER_LEBEN 2
#define START_LEBEN 3
#define VERLETZT_DAUER 60
#define SCHLAG_DAUER 12     /* Bilder, in denen der Schlag wirkt */
#define SCHLAG_REICHWEITE 24
#define SPAWN_ABSTAND 120   /* Bilder zwischen zwei neuen Gegnern */

/* Ein Listenelement ist zugleich ein Gegner: Daten und next-Pointer in einem Struct */
typedef struct Gegner {
    Rectangle box;
    int hp;
    struct Gegner *next;
} Gegner;

typedef struct {
    Rectangle figur;
    Gegner *gegner;     /* Anfang der Liste, NULL bei leerer Liste */
    int punkte;
    int leben;
    int verletzt_timer;
    int schlag_timer;
    int spawn_timer;
} Spiel;

/* ---------------------------------------------------------------------------
 * Die Liste
 * --------------------------------------------------------------------------- */

/*
 * Neuen Gegner vorne einfügen. Rückgabe: der neue Anfang der Liste.
 * Aufruf:  spiel.gegner = gegner_einfuegen(spiel.gegner, x, y);
 * (Ohne Doppelpointer: Die Funktion gibt den neuen Anfang zurück, der Aufrufer speichert ihn.)
 */
static Gegner *gegner_einfuegen(Gegner *liste, float x, float y)
{
    Gegner *g = malloc(sizeof(Gegner));
    if (g == NULL)
    {
        return liste;   /* kein Speicher: Liste bleibt, wie sie ist */
    }
    g->box.x = x;
    g->box.y = y;
    g->box.width = FIGUR_GROESSE;
    g->box.height = FIGUR_GROESSE;
    g->hp = GEGNER_LEBEN;
    g->next = liste;    /* der alte Anfang wird zum zweiten Element */
    return g;
}

/*
 * Alle Gegner mit hp <= 0 aus der Liste nehmen und freigeben (die einzige Löschstelle).
 * prev ist das Element vor curr; ohne prev ließe sich curr nicht aushängen.
 * Rückgabe: der (eventuell neue) Anfang der Liste.
 */
static Gegner *tote_entfernen(Gegner *liste)
{
    Gegner *prev = NULL;
    Gegner *curr = liste;

    while (curr != NULL)
    {
        Gegner *naechster = curr->next;   /* merken, bevor curr freigegeben wird */

        if (curr->hp <= 0)
        {
            if (prev == NULL)
            {
                liste = naechster;        /* curr war der Anfang */
            }
            else
            {
                prev->next = naechster;   /* curr überspringen */
            }
            free(curr);                   /* danach nie wieder curr benutzen */
        }
        else
        {
            prev = curr;                  /* curr bleibt, wird zum Vorgänger */
        }
        curr = naechster;
    }
    return liste;
}

/* Alles freigeben: erst next merken, dann free */
static void gegner_freigeben(Gegner *liste)
{
    while (liste != NULL)
    {
        Gegner *naechster = liste->next;
        free(liste);
        liste = naechster;
    }
}

/* ---------------------------------------------------------------------------
 * Das Spiel
 * --------------------------------------------------------------------------- */

typedef enum { TITEL, SPIEL, ENDE } Zustand;

static void spiel_zuruecksetzen(Spiel *s)
{
    gegner_freigeben(s->gegner);   /* alte Gegner weg, sonst bliebe der Speicher belegt */
    s->gegner = NULL;
    s->figur.x = 384;
    s->figur.y = 200;
    s->figur.width = FIGUR_GROESSE;
    s->figur.height = FIGUR_GROESSE;
    s->punkte = 0;
    s->leben = START_LEBEN;
    s->verletzt_timer = 0;
    s->schlag_timer = 0;
    s->spawn_timer = 0;
}

static void spiel_aktualisieren(Spiel *s)
{
    /* Figur bewegen und im Fenster halten */
    if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) s->figur.x -= TEMPO;
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) s->figur.x += TEMPO;
    if (IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W)) s->figur.y -= TEMPO;
    if (IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S)) s->figur.y += TEMPO;
    if (s->figur.x < 0) s->figur.x = 0;
    if (s->figur.y < 0) s->figur.y = 0;
    if (s->figur.x > FENSTER_BREITE - FIGUR_GROESSE) s->figur.x = FENSTER_BREITE - FIGUR_GROESSE;
    if (s->figur.y > FENSTER_HOEHE - FIGUR_GROESSE)  s->figur.y = FENSTER_HOEHE - FIGUR_GROESSE;

    /* Alle zwei Sekunden ein neuer Gegner an einer zufälligen Stelle am Rand */
    s->spawn_timer--;
    if (s->spawn_timer <= 0)
    {
        s->spawn_timer = SPAWN_ABSTAND;
        float x = (GetRandomValue(0, 1) == 0) ? 0.0f : (float)(FENSTER_BREITE - FIGUR_GROESSE);
        float y = (float)GetRandomValue(0, FENSTER_HOEHE - FIGUR_GROESSE);
        s->gegner = gegner_einfuegen(s->gegner, x, y);
    }

    /* Schlag auslösen. Der Schlagbereich ist die Figur, an allen Seiten etwas größer. */
    if (IsKeyPressed(KEY_SPACE) && s->schlag_timer == 0)
    {
        s->schlag_timer = SCHLAG_DAUER;
        for (Gegner *g = s->gegner; g != NULL; g = g->next)
        {
            Rectangle bereich = s->figur;
            bereich.x -= SCHLAG_REICHWEITE;
            bereich.y -= SCHLAG_REICHWEITE;
            bereich.width += 2 * SCHLAG_REICHWEITE;
            bereich.height += 2 * SCHLAG_REICHWEITE;
            if (CheckCollisionRecs(bereich, g->box))
            {
                g->hp--;
                if (g->hp <= 0)
                {
                    s->punkte++;
                }
            }
        }
        s->gegner = tote_entfernen(s->gegner);
    }

    /* Alle Gegner laufen auf die Figur zu; Berührung kostet ein Leben (wie in Stufe 2) */
    for (Gegner *g = s->gegner; g != NULL; g = g->next)
    {
        if (g->box.x < s->figur.x) g->box.x += GEGNER_TEMPO;
        if (g->box.x > s->figur.x) g->box.x -= GEGNER_TEMPO;
        if (g->box.y < s->figur.y) g->box.y += GEGNER_TEMPO;
        if (g->box.y > s->figur.y) g->box.y -= GEGNER_TEMPO;

        if (CheckCollisionRecs(s->figur, g->box) && s->verletzt_timer == 0)
        {
            s->leben--;
            s->verletzt_timer = VERLETZT_DAUER;
        }
    }

    if (s->verletzt_timer > 0) s->verletzt_timer--;
    if (s->schlag_timer > 0) s->schlag_timer--;
}

static void spiel_zeichnen(const Spiel *s)
{
    for (const Gegner *g = s->gegner; g != NULL; g = g->next)
    {
        DrawRectangleRec(g->box, (g->hp == 1) ? ORANGE : MAROON);   /* angeschlagen: heller */
    }
    if (s->verletzt_timer / 4 % 2 == 0)
    {
        DrawRectangleRec(s->figur, DARKBLUE);
    }
    if (s->schlag_timer > 0)
    {
        DrawRectangleLines((int)s->figur.x - SCHLAG_REICHWEITE, (int)s->figur.y - SCHLAG_REICHWEITE,
                           FIGUR_GROESSE + 2 * SCHLAG_REICHWEITE, FIGUR_GROESSE + 2 * SCHLAG_REICHWEITE, DARKGRAY);
    }
    DrawText(TextFormat("Besiegt: %d   Leben: %d", s->punkte, s->leben), 10, 10, 20, DARKGRAY);
}

int main(void)
{
    InitWindow(FENSTER_BREITE, FENSTER_HOEHE, "Stufe 3");
    SetTargetFPS(60);

    Spiel spiel;
    spiel.gegner = NULL;   /* vor dem ersten Zurücksetzen: leere Liste */
    spiel_zuruecksetzen(&spiel);
    Zustand zustand = TITEL;

    while (!WindowShouldClose())
    {
        if (zustand == TITEL && IsKeyPressed(KEY_ENTER))
        {
            spiel_zuruecksetzen(&spiel);
            zustand = SPIEL;
        }
        else if (zustand == SPIEL)
        {
            spiel_aktualisieren(&spiel);
            if (spiel.leben <= 0) zustand = ENDE;
        }
        else if (zustand == ENDE && IsKeyPressed(KEY_ENTER))
        {
            zustand = TITEL;
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        if (zustand == TITEL)
        {
            DrawText("Stufe 3", 300, 160, 60, DARKBLUE);
            DrawText("Eingabetaste: Start", 300, 240, 24, DARKGRAY);
        }
        else if (zustand == SPIEL)
        {
            spiel_zeichnen(&spiel);
        }
        else
        {
            DrawText("Ende", 330, 160, 60, MAROON);
            DrawText(TextFormat("Besiegt: %d", spiel.punkte), 330, 240, 24, DARKGRAY);
        }
        EndDrawing();
    }

    gegner_freigeben(spiel.gegner);   /* vor dem Beenden alles zurückgeben */
    CloseWindow();
    return 0;
}
