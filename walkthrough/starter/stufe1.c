/*
 * Stufe 1: Fenster, Game Loop, eine Figur, die Sie steuern.
 *
 * Bauen und starten:  make stufe1 && ./stufe1
 * Steuerung: Pfeiltasten oder WASD bewegen das Rechteck, die Leertaste gibt einen Punkt.
 *
 * Das ist das Gerüst aus Kapitel 1 in kleinster Form: einlesen, ändern, zeichnen, 60-mal pro Sekunde.
 */
#include <stdbool.h>
#include "raylib.h"

#define FENSTER_BREITE 800
#define FENSTER_HOEHE 450
#define FIGUR_GROESSE 32
#define TEMPO 4   /* Pixel pro Bild */

/* Was der Spieler gerade drückt (wie Input in game.h) */
typedef struct {
    bool links, rechts, hoch, runter;
} Eingabe;

/* Alles, was zur Figur gehört (wie Player in player.h) */
typedef struct {
    float x, y;
    int punkte;
} Figur;

static Eingabe eingabe_lesen(void)
{
    Eingabe e;
    e.links  = IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A);
    e.rechts = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
    e.hoch   = IsKeyDown(KEY_UP)    || IsKeyDown(KEY_W);
    e.runter = IsKeyDown(KEY_DOWN)  || IsKeyDown(KEY_S);
    return e;
}

/* f ist ein Pointer: Die Funktion ändert die Figur des Aufrufers, nicht eine Kopie. */
static void bewege(Figur *f, Eingabe e)
{
    if (e.links)  f->x -= TEMPO;
    if (e.rechts) f->x += TEMPO;
    if (e.hoch)   f->y -= TEMPO;
    if (e.runter) f->y += TEMPO;

    /* Im Fenster bleiben */
    if (f->x < 0) f->x = 0;
    if (f->y < 0) f->y = 0;
    if (f->x > FENSTER_BREITE - FIGUR_GROESSE) f->x = FENSTER_BREITE - FIGUR_GROESSE;
    if (f->y > FENSTER_HOEHE - FIGUR_GROESSE)  f->y = FENSTER_HOEHE - FIGUR_GROESSE;
}

int main(void)
{
    InitWindow(FENSTER_BREITE, FENSTER_HOEHE, "Stufe 1");
    SetTargetFPS(60);

    Figur figur;
    figur.x = 100;
    figur.y = 100;
    figur.punkte = 0;

    while (!WindowShouldClose())
    {
        /* 1. Eingabe, 2. Zustand ändern */
        bewege(&figur, eingabe_lesen());
        if (IsKeyPressed(KEY_SPACE))
        {
            figur.punkte++;
        }

        /* 3. Zeichnen */
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawRectangle((int)figur.x, (int)figur.y, FIGUR_GROESSE, FIGUR_GROESSE, DARKBLUE);
        DrawText(TextFormat("Punkte: %d", figur.punkte), 10, 10, 20, DARKGRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
