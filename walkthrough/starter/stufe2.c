/*
 * Stufe 2: Zustände, Kollision und Timer.
 *
 * Bauen und starten:  make stufe2 && ./stufe2
 * Steuerung: Pfeiltasten oder WASD, Eingabetaste startet. Sammeln Sie Münzen, weichen Sie dem Gegner aus.
 *
 * Neu gegenüber Stufe 1: ein Titel- und ein Endbildschirm, eine Münze und ein Gegner,
 * Leben und eine kurze Unverwundbarkeit nach einem Treffer (dasselbe Muster wie hurt_timer in Kapitel 5).
 */
#include <stdbool.h>
#include "raylib.h"

#define FENSTER_BREITE 800
#define FENSTER_HOEHE 450
#define FIGUR_GROESSE 32
#define TEMPO 4
#define GEGNER_TEMPO 2
#define START_LEBEN 3
#define VERLETZT_DAUER 60   /* Bilder, also etwa eine Sekunde */

typedef struct {
    Rectangle figur;    /* Rectangle: x, y, width, height (alles float) */
    Rectangle muenze;
    Rectangle gegner;
    int punkte;
    int leben;
    int verletzt_timer; /* > 0: gerade getroffen, kurz unverwundbar */
} Spiel;

/* WALK-BEGIN: zustand */
typedef enum { TITEL, SPIEL, ENDE } Zustand;

/* Welcher Bildschirm kommt als Nächstes? Ohne Änderung bleibt es beim alten Zustand. */
static Zustand naechster_zustand(Zustand z, const Spiel *s)
{
    switch (z)
    {
        case TITEL:
            if (IsKeyPressed(KEY_ENTER)) return SPIEL;
            break;
        case SPIEL:
            if (s->leben <= 0) return ENDE;
            break;
        case ENDE:
            if (IsKeyPressed(KEY_ENTER)) return TITEL;
            break;
    }
    return z;
}
/* WALK-END: zustand */

static void muenze_neu(Spiel *s)
{
    s->muenze.x = (float)GetRandomValue(0, FENSTER_BREITE - 24);
    s->muenze.y = (float)GetRandomValue(40, FENSTER_HOEHE - 24);
}

/* Alles auf den Anfang setzen (Feld für Feld, ohne Struct-Literal) */
static void spiel_zuruecksetzen(Spiel *s)
{
    s->figur.x = 100;  s->figur.y = 200;  s->figur.width = FIGUR_GROESSE;  s->figur.height = FIGUR_GROESSE;
    s->gegner.x = 600; s->gegner.y = 300; s->gegner.width = FIGUR_GROESSE; s->gegner.height = FIGUR_GROESSE;
    s->muenze.width = 24;
    s->muenze.height = 24;
    muenze_neu(s);
    s->punkte = 0;
    s->leben = START_LEBEN;
    s->verletzt_timer = 0;
}

static void spiel_aktualisieren(Spiel *s, Sound ton)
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

    /* Gegner läuft auf die Figur zu, aber langsamer als sie */
    if (s->gegner.x < s->figur.x) s->gegner.x += GEGNER_TEMPO;
    if (s->gegner.x > s->figur.x) s->gegner.x -= GEGNER_TEMPO;
    if (s->gegner.y < s->figur.y) s->gegner.y += GEGNER_TEMPO;
    if (s->gegner.y > s->figur.y) s->gegner.y -= GEGNER_TEMPO;

    /* WALK-BEGIN: kollision */
    if (CheckCollisionRecs(s->figur, s->muenze))
    {
        s->punkte++;
        muenze_neu(s);
        if (IsSoundValid(ton)) PlaySound(ton);   /* ohne Tonausgabe ist der Sound ungültig: dann still */
    }
    if (CheckCollisionRecs(s->figur, s->gegner) && s->verletzt_timer == 0)
    {
        s->leben--;
        s->verletzt_timer = VERLETZT_DAUER;
    }
    /* WALK-END: kollision */

    /* WALK-BEGIN: timer */
    if (s->verletzt_timer > 0)
    {
        s->verletzt_timer--;   /* ein Bild vergangen; bei 0 ist die Figur wieder verwundbar */
    }
    /* WALK-END: timer */
}

static void spiel_zeichnen(const Spiel *s)
{
    DrawRectangleRec(s->muenze, GOLD);
    DrawRectangleRec(s->gegner, MAROON);

    /* Während der Unverwundbarkeit blinkt die Figur: abwechselnd vier Bilder sichtbar, vier unsichtbar */
    if (s->verletzt_timer / 4 % 2 == 0)
    {
        DrawRectangleRec(s->figur, DARKBLUE);
    }
    DrawText(TextFormat("Punkte: %d   Leben: %d", s->punkte, s->leben), 10, 10, 20, DARKGRAY);
}

int main(void)
{
    /* Dateien wie ton.ogg liegen neben dem Programm, egal von wo aus Sie es starten */
    ChangeDirectory(GetApplicationDirectory());

    InitWindow(FENSTER_BREITE, FENSTER_HOEHE, "Stufe 2");
    InitAudioDevice();
    SetTargetFPS(60);
    Sound ton = LoadSound("ton.ogg");

    Spiel spiel;
    spiel_zuruecksetzen(&spiel);
    Zustand zustand = TITEL;

    while (!WindowShouldClose())
    {
        Zustand neu = naechster_zustand(zustand, &spiel);
        if (neu == SPIEL && zustand != SPIEL)
        {
            spiel_zuruecksetzen(&spiel);   /* neues Spiel */
        }
        zustand = neu;

        if (zustand == SPIEL)
        {
            spiel_aktualisieren(&spiel, ton);
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        switch (zustand)
        {
            case TITEL:
                DrawText("Stufe 2", 300, 160, 60, DARKBLUE);
                DrawText("Eingabetaste: Start", 300, 240, 24, DARKGRAY);
                break;
            case SPIEL:
                spiel_zeichnen(&spiel);
                break;
            case ENDE:
                DrawText("Ende", 330, 160, 60, MAROON);
                DrawText(TextFormat("Punkte: %d", spiel.punkte), 330, 240, 24, DARKGRAY);
                break;
        }
        EndDrawing();
    }

    if (IsSoundValid(ton)) UnloadSound(ton);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
