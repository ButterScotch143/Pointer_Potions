#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "ui.h"

#define SCREEN_W 1280
#define SCREEN_H 720

#define VIAL_W 76.0f
#define VIAL_H 190.0f
#define VIAL_Y 190.0f

static const Color BG = {18, 16, 35, 255};
static const Color PANEL = {35, 29, 59, 255};
static const Color PANEL_LIGHT = {48, 39, 75, 255};
static const Color UI_GOLD = {239, 190, 91, 255};
static const Color CREAM = {247, 236, 211, 255};
static const Color MUTED = {174, 163, 194, 255};

static Texture2D title_art;
static bool title_art_loaded = false;

static Texture2D cutscene_tex[NUM_CUTSCENES][CUTSCENE_PAGES];
static bool cutscene_loaded[NUM_CUTSCENES] = { false, false };

static const char *cutscene_folder[NUM_CUTSCENES] = {
    "introCutscene",
    "finaleCutscene"
};

static const char *cutscene_text[NUM_CUTSCENES][CUTSCENE_PAGES] = {
    {
        "It was a quiet, peaceful night...",
        "Inside a tower, a wizard was busy with their work...",
        "They were experimenting with different magical recipes for their potions.",
        "Everything was going smoothly, until...",
        ""
    },
    {
        "While trying to clean up all the potions, a magic spell suddenly triggered in one of the vials!",
        "What is this... it created a summoning circle on the ceiling...?",
        "What?! A demon came out of the circle?!",
        "Why on earth did that spell summon a demon?! This isn't supposed to happen!!!",
        "There's no choice... the wizard must fight the demon using spells!"
    }
};

/* -------------------------------------------------
   IMAGE ASSETS AND CUTSCENES
------------------------------------------------- */

void unload_title_art(void)
{
    if (title_art_loaded)
        UnloadTexture(title_art);
}

/* -------------------------------------------------
   RIDDLES
------------------------------------------------- */

typedef struct {
    const char *question;
    const char *answers[4];
    int correct_answer;
} Riddle;

static const Riddle riddles[] = {
    {
        "What has hands but cannot clap?",
        {"A clock", "A robot", "A person", "A tree"},
        0
    },
    {
        "What has keys but no locks?",
        {"A door", "A keyboard", "A box", "A car"},
        1
    },
    {
        "What gets wetter the more it dries?",
        {"A towel", "A sponge", "A cloud", "A river"},
        0
    },
    {
        "What has a neck but no head?",
        {"A snake", "A bottle", "A shirt", "A giraffe"},
        1
    },
    {
        "What has many teeth but cannot bite?",
        {"A dog", "A comb", "A shark", "A zipper"},
        1
    },
    {
        "What goes up but never comes down?",
        {"A balloon", "Smoke", "Your age", "An elevator"},
        2
    },
    {
        "I speak without a mouth and hear without ears. What am I?",
        {"An echo", "A ghost", "The wind", "A shadow"},
        0
    },
    {
        "The more of this there is, the less you see. What is it?",
        {"Fog", "Darkness", "Smoke", "Light"},
        1
    },
    {
        "What has cities, but no houses; forests, but no trees; and\nwater, but no fish?",
        {"A painting", "A dream", "A map", "A globe"},
        2
    },
    {
        "What can you break, even if you never pick it up or touch\nit?",
        {"Glass", "A promise", "Silence", "A record"},
        1
    },
    {
        "I have branches, but no fruit, trunk, or leaves. What am I?",
        {"A river", "A bank", "A library", "A family tree"},
        1
    }
};

#define RIDDLE_COUNT (sizeof(riddles) / sizeof(riddles[0]))

static int current_riddle = 0;

void select_random_riddle(void)
{
    current_riddle = rand() % RIDDLE_COUNT;
}

/* -------------------------------------------------
   POTION COLORS
------------------------------------------------- */

static const Color POTION_COLORS[] = {
    {0, 0, 0, 0},
    {235, 76, 91, 255},
    {76, 145, 235, 255},
    {245, 198, 75, 255},
    {83, 190, 126, 255},
    {185, 105, 224, 255},
    {238, 132, 65, 255}
};

static Color potion_color(int id)
{
    if (id < 1 || id > 6)
        return LIGHTGRAY;

    return POTION_COLORS[id];
}

/* -------------------------------------------------
   BACKGROUND
------------------------------------------------- */

static void draw_background(void)
{
    ClearBackground(BG);

    for (int i = 0; i < 45; i++) {
        int x = (i * 173 + 37) % SCREEN_W;
        int y = (i * 97 + 23) % SCREEN_H;

        DrawCircle(
            x, y,
            (i % 3 == 0) ? 2.0f : 1.0f,
            (Color){120, 101, 157, 90}
        );
    }

    DrawRectangle(0, 0, SCREEN_W, 6, UI_GOLD);
    DrawRectangle(0, SCREEN_H - 5, SCREEN_W, 5, PANEL);
}

static void draw_panel(Rectangle r)
{
    DrawRectangleRounded(r, 0.06f, 12, PANEL);

    DrawRectangleRoundedLines(
        r, 0.06f, 12,
        (Color){111, 94, 143, 180}
    );
}

/* -------------------------------------------------
   BUTTON
------------------------------------------------- */

static bool button(Rectangle r, const char *label, bool highlighted)
{
    Vector2 mouse = GetMousePosition();

    bool hover = CheckCollisionPointRec(mouse, r);

    Color fill;

    if (highlighted) {
        fill = hover
            ? (Color){255, 215, 125, 255}
            : UI_GOLD;
    } else {
        fill = hover
            ? (Color){87, 70, 119, 255}
            : PANEL_LIGHT;
    }

    DrawRectangleRounded(r, 0.20f, 12, fill);

    DrawRectangleRoundedLines(
        r, 0.20f, 12,
        highlighted ? UI_GOLD : (Color){111, 94, 143, 255}
    );

    int font = 20;
    int width = MeasureText(label, font);

    Color text_color = highlighted ? BG : CREAM;

    DrawText(
        label,
        (int)(r.x + (r.width - width) / 2),
        (int)(r.y + (r.height - font) / 2),
        font,
        text_color
    );

    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

/* -------------------------------------------------
   TITLES
------------------------------------------------- */

static void title_text(const char *subtitle)
{
    const char *title = "POINTER POTIONS";

    int width = MeasureText(title, 48);

    DrawText(
        title,
        (SCREEN_W - width) / 2,
        55,
        48,
        UI_GOLD
    );

    int sub_width = MeasureText(subtitle, 19);

    DrawText(
        subtitle,
        (SCREEN_W - sub_width) / 2,
        115,
        19,
        CREAM
    );
}

/* -------------------------------------------------
   VIAL POSITION
------------------------------------------------- */

static float get_vial_spacing(int n)
{
    return (n <= 4) ? 65.0f : 30.0f;
}

static float get_vial_start_x(int n)
{
    float spacing = get_vial_spacing(n);
    float total = n * VIAL_W + (n - 1) * spacing;

    return (SCREEN_W - total) / 2.0f;
}

/* -------------------------------------------------
   VIAL DRAWING
------------------------------------------------- */

static void draw_vial(
    const Vial *vial,
    int index,
    float x,
    float y,
    bool selected,
    bool hinted
)
{
    Rectangle glass = {
        x, y, VIAL_W, VIAL_H
    };

    if (hinted) {
        DrawRectangleRounded(
            (Rectangle){x - 7, y - 7, VIAL_W + 14, VIAL_H + 35},
            0.16f, 10,
            (Color){239, 190, 91, 45}
        );
    }

    if (selected) {
        DrawRectangleRounded(
            (Rectangle){x - 8, y - 8, VIAL_W + 16, VIAL_H + 36},
            0.16f, 10,
            (Color){100, 160, 255, 55}
        );
    }

    /* Glass body */
    DrawRectangleRounded(
        glass,
        0.18f,
        12,
        (Color){210, 225, 255, 24}
    );

    /* Liquid layers */
    for (int slot = 0; slot <= vial->top_idx && slot < 4; slot++) {

        float liquid_h = 39.0f;

        float lx = x + 8;
        float ly = y + VIAL_H - 8 - (slot + 1) * liquid_h;

        Rectangle liquid = {
            lx,
            ly,
            VIAL_W - 16,
            liquid_h - 2
        };

        Color liquid_color = potion_color(vial->slots[slot]);

        DrawRectangleRounded(
            liquid,
            0.12f,
            8,
            liquid_color
        );

        /* Animated liquid surface */
        if (slot == vial->top_idx) {

            float wave_time = (float)GetTime() * 3.0f;

            for (int i = 0; i < 20; i++) {

                float px1 = lx + i * 3.0f;
                float px2 = px1 + 3.0f;

                float py1 = ly + sinf(wave_time + i * 0.35f) * 2.0f;
                float py2 = ly + sinf(wave_time + (i + 1) * 0.35f) * 2.0f;

                DrawLineEx(
                    (Vector2){px1, py1},
                    (Vector2){px2, py2},
                    3.0f,
                    Fade(WHITE, 0.45f)
                );
            }

            /* Bubbles */
            DrawCircleV(
                (Vector2){
                    lx + 20 + sinf(wave_time) * 5,
                    ly + 22 + sinf(wave_time * 1.5f) * 5
                },
                2.5f,
                Fade(WHITE, 0.45f)
            );

            DrawCircleV(
                (Vector2){
                    lx + 45 + cosf(wave_time) * 4,
                    ly + 12 + cosf(wave_time * 1.3f) * 4
                },
                2.0f,
                Fade(WHITE, 0.35f)
            );
        }

        /* Liquid reflection */
        DrawRectangle(
            (int)lx + 4,
            (int)ly + 6,
            5,
            (int)liquid_h - 14,
            Fade(WHITE, 0.25f)
        );
    }

    /* Glass outline */
    DrawRectangleRoundedLines(
        glass,
        0.18f,
        12,
        selected ? SKYBLUE : (Color){195, 207, 231, 210}
    );

    DrawLine(
        (int)(x + 5),
        (int)(y + VIAL_H - 3),
        (int)(x + VIAL_W - 5),
        (int)(y + VIAL_H - 3),
        (Color){210, 225, 255, 190}
    );

    /* Vial label */
    char label[24];

    snprintf(label, sizeof(label), "VIAL %d", index + 1);

    int label_width = MeasureText(label, 15);

    DrawText(
        label,
        (int)(x + (VIAL_W - label_width) / 2),
        (int)(y + VIAL_H + 12),
        15,
        selected ? SKYBLUE : MUTED
    );
}

/* -------------------------------------------------
   MAIN MENU
------------------------------------------------- */

/* -------------------------------------------------
   ANIMATED MENU BUBBLES
------------------------------------------------- */

static void draw_menu_bubbles(void)
{
    float time = (float)GetTime();

    for (int i = 0; i < 18; i++)
    {
        float radius = 5.0f + (i % 5) * 2.0f;

        float cycle = 5.0f + (i % 4) * 1.2f;

        float phase = fmodf(
            time + i * 0.83f,
            cycle
        );

        float progress = phase / cycle;

        /* FIXED HORIZONTAL POSITIONS */
        float x = (float)((i * 157 + 83) % SCREEN_W);

        /* FLOATING UPWARD */
        float y = SCREEN_H + radius -
            progress * (SCREEN_H + radius * 2.0f);

        Color bubble_color = {
            140, 190, 255, 75
        };

        /* DRAW BUBBLE */
        if (progress < 0.94f)
        {
            DrawCircleLines(
                (int)x,
                (int)y,
                radius,
                bubble_color
            );

            DrawCircleV(
                (Vector2){
                    x - radius * 0.3f,
                    y - radius * 0.3f
                },
                radius * 0.18f,
                Fade(WHITE, 0.65f)
            );
        }

        /* POPPING EFFECT NEAR THE TOP */
        else
        {
            float pop_progress =
                (progress - 0.94f) / 0.06f;

            float pop_radius =
                radius * (1.0f + pop_progress * 1.8f);

            DrawCircleLines(
                (int)x,
                (int)(radius + 8),
                pop_radius,
                Fade(
                    (Color){140, 190, 255, 255},
                    1.0f - pop_progress
                )
            );

            /* SMALL POP PARTICLES */
            for (int p = 0; p < 4; p++)
            {
                float angle = p * 1.570796f;

                float distance =
                    pop_progress * radius * 2.0f;

                Vector2 particle = {
                    x + cosf(angle) * distance,
                    radius + 8 + sinf(angle) * distance
                };

                DrawCircleV(
                    particle,
                    2.0f * (1.0f - pop_progress),
                    Fade(WHITE, 1.0f - pop_progress)
                );
            }
        }
    }
}

void draw_main_menu(void)
{
    draw_background();

    draw_menu_bubbles();

    if (!title_art_loaded)
    {
        title_art = LoadTexture("DrawnAssets/TitleArt.png");
        SetTextureFilter(title_art, TEXTURE_FILTER_BILINEAR);
        title_art_loaded = true;
    }

    float scale = 0.7f;
    float art_width = title_art.width * scale;

    DrawTextureEx(
        title_art,
        (Vector2){ (SCREEN_W - art_width) / 2.0f, 12 },
        0.0f, scale, WHITE
    );

    const char *subtitle = "THE ALCHEMY LAB | A LIQUID SORTING PUZZLE";
    int subtitle_width = MeasureText(subtitle, 19);

    DrawText(
        subtitle,
        (SCREEN_W - subtitle_width) / 2,
        190,
        19,
        CREAM
    );

    DrawText(
        "Sort every potion. Master the art of alchemy!",
        380, 215, 22, MUTED
    );

    draw_panel((Rectangle){415, 245, 450, 390});

    float x = 465;
    float y = 280;
    float width = 350;
    float height = 58;
    float gap = 16;

    button((Rectangle){x, y, width, height}, "NEW GAME", true);

    button(
        (Rectangle){x, y + (height + gap), width, height},
        "CONTINUE", false
    );

    button(
        (Rectangle){x, y + 2 * (height + gap), width, height},
        "INSTRUCTIONS", false
    );

    button(
        (Rectangle){x, y + 3 * (height + gap), width, height},
        "EXIT", false
    );

    const char *footer = "A POTION SORTING GAME MADE WITH C AND RAYLIB";

    int footer_width = MeasureText(footer, 14);

    DrawText(
        footer,
        (SCREEN_W - footer_width) / 2,
        680,
        14,
        MUTED
    );
}

/* -------------------------------------------------
   INSTRUCTIONS
------------------------------------------------- */

void draw_instructions(void)
{
    draw_background();

    title_text("HOW TO PLAY");

    draw_panel((Rectangle){190, 175, 900, 415});

    const char *lines[] = {
        "01   Select a vial, then select a destination vial.",
        "02   Pour into an empty vial or onto the same color.",
        "03   Matching top layers move together when possible.",
        "04   Each vial holds up to four liquid units.",
        "05   Sort every color into a full vial to win.",
        "06   Hints suggest moves. Undo reverses your last move.",
        "07   Answer riddles to earn five extra moves."
    };

    for (int i = 0; i < 7; i++) {

        DrawCircle(
            235, 235 + i * 47,
            4, UI_GOLD
        );

        DrawText(
            lines[i],
            255,
            225 + i * 47,
            20,
            CREAM
        );
    }

    button(
        (Rectangle){490, 615, 300, 54},
        "BACK TO MENU",
        true
    );
}

/* -------------------------------------------------
   LIQUID POURING ANIMATION
------------------------------------------------- */

static void draw_liquid_stream(
    float sx,
    float sy,
    float tx,
    float ty,
    Color liquid_color,
    float progress
)
{
    float time = (float)GetTime();

    float cx = (sx + tx) / 2.0f;
    float cy = sy - 75.0f;

    Vector2 previous = {sx, sy};

    /* Curved liquid stream */
    for (int i = 1; i <= 35; i++) {

        float t = (float)i / 35.0f;

        if (t > progress)
            break;

        float inv = 1.0f - t;

        float wave = sinf(time * 12.0f + t * 18.0f) * 2.5f;

        Vector2 current = {
            inv * inv * sx + 2 * inv * t * cx + t * t * tx + wave,
            inv * inv * sy + 2 * inv * t * cy + t * t * ty
        };

        float thickness =
            8.0f + sinf(t * 20.0f + time * 8.0f) * 1.5f;

        DrawLineEx(
            previous,
            current,
            thickness,
            liquid_color
        );

        DrawLineEx(
            previous,
            current,
            2.0f,
            Fade(WHITE, 0.45f)
        );

        previous = current;
    }

    /* Moving droplets */
    for (int i = 0; i < 12; i++) {

        float t = fmodf(
            time * 1.4f + i * 0.085f,
            1.0f
        );

        if (t > progress)
            continue;

        float inv = 1.0f - t;

        float wave = sinf(time * 10.0f + i) * 3.0f;

        Vector2 drop = {
            inv * inv * sx + 2 * inv * t * cx + t * t * tx + wave,
            inv * inv * sy + 2 * inv * t * cy + t * t * ty
        };

        float radius = 2.0f + (i % 3);

        DrawCircleV(drop, radius, liquid_color);
        DrawCircleV(drop, radius * 0.4f, Fade(WHITE, 0.65f));
    }

    /* Splash effect */
    if (progress > 0.75f) {

        float splash_progress = (progress - 0.75f) / 0.25f;

        for (int i = 0; i < 8; i++) {

            float angle = i * 0.785398f;

            float distance = splash_progress * 17.0f;

            Vector2 splash = {
                tx + cosf(angle) * distance,
                ty + sinf(angle) * distance
            };

            DrawCircleV(
                splash,
                2.5f * (1.0f - splash_progress * 0.4f),
                liquid_color
            );
        }
    }
}

/* -------------------------------------------------
   GAME SCREEN
------------------------------------------------- */

void draw_game_screen(
    const GameState *game,
    int selected_vial,
    int hint_from,
    int hint_to,
    const char *message,
    float animation_progress,
    int anim_from,
    int anim_to
)
{
    draw_background();

    /* Header */
    DrawText("POINTER POTIONS", 45, 25, 30, UI_GOLD);

    char header[128];

    snprintf(
        header,
        sizeof(header),
        "LEVEL %d       MOVES: %d       HINTS: %d       POWER-UPS: %d",
        game->level,
        game->moves_remaining,
        game->hints_remaining,
        game->powerups_remaining
    );

    DrawText(header, 45, 75, 18, CREAM);

    DrawLine(
        45, 112,
        1235, 112,
        (Color){111, 94, 143, 180}
    );

    /* Game board */
    draw_panel((Rectangle){65, 145, 1150, 340});

    int n = game->num_vials;

    float spacing = get_vial_spacing(n);
    float start_x = get_vial_start_x(n);

    /* Draw all vials */
    for (int i = 0; i < n; i++) {

        bool hinted =
            (i == hint_from || i == hint_to) && hint_from >= 0;

        draw_vial(
            &game->vials[i],
            i,
            start_x + i * (VIAL_W + spacing),
            VIAL_Y,
            i == selected_vial,
            hinted
        );
    }

    /* Realistic liquid pouring */
    if (
        animation_progress > 0.0f &&
        anim_from >= 0 &&
        anim_to >= 0 &&
        anim_from < n &&
        anim_to < n
    )
    {
        float sx = start_x +
            anim_from * (VIAL_W + spacing) + VIAL_W / 2;

        float tx = start_x +
            anim_to * (VIAL_W + spacing) + VIAL_W / 2;

        float direction = (tx > sx) ? 1.0f : -1.0f;

        int top = game->vials[anim_from].top_idx;

        if (top >= 0 && top < VIAL_CAPACITY) {

            Color liquid_color = potion_color(
                game->vials[anim_from].slots[top]
            );

            float source_x = sx + direction * 20.0f;
            float source_y = VIAL_Y + 8.0f;

            float target_x = tx - direction * 5.0f;
            float target_y = VIAL_Y + 12.0f;

            draw_liquid_stream(
                source_x,
                source_y,
                target_x,
                target_y,
                liquid_color,
                animation_progress
            );
        }
    }

    /* Instructions and feedback */
    if (message && message[0]) {

        int message_width = MeasureText(message, 19);

        DrawText(
            message,
            (SCREEN_W - message_width) / 2,
            505,
            19,
            UI_GOLD
        );

    } else {

        const char *instruction =
            "SELECT A SOURCE VIAL, THEN A DESTINATION VIAL";

        int instruction_width = MeasureText(instruction, 18);

        DrawText(
            instruction,
            (SCREEN_W - instruction_width) / 2,
            505,
            18,
            MUTED
        );
    }

    /* Control buttons */
    float bx = 179;
    float by = 565;
    float button_width = 170;
    float button_height = 55;
    float gap = 18;

    button(
        (Rectangle){bx, by, button_width, button_height},
        "HINT",
        false
    );

    button(
        (Rectangle){bx + (button_width + gap), by, button_width, button_height},
        "UNDO",
        false
    );

    bool can_use_powerup = (game->powerups_remaining > 0);

    button(
        (Rectangle){bx + 2 * (button_width + gap), by, button_width, button_height},
        can_use_powerup ? "POWER-UP" : "LOCKED",
        can_use_powerup
    );

    button(
        (Rectangle){bx + 3 * (button_width + gap), by, button_width, button_height},
        "RESTART",
        false
    );

    button(
        (Rectangle){bx + 4 * (button_width + gap), by, button_width, button_height},
        "MENU",
        false
    );

    DrawText(
        "POINTER POTIONS  |  ALCHEMY LAB",
        45, 675, 14, MUTED
    );
}

/* -------------------------------------------------
   END SCREEN
------------------------------------------------- */

void draw_end_screen(const GameState *game)
{
    draw_background();

    title_text(
        game->is_won
            ? "POTION MASTERED!"
            : "THE MIXTURE FAILED"
    );

    draw_panel((Rectangle){320, 185, 640, 430});

    const char *line = game->is_won
        ? "Every potion has found its proper color."
        : "You ran out of moves. Try another mixture.";

    int width = MeasureText(line, 21);

    DrawText(
        line,
        (SCREEN_W - width) / 2,
        250,
        21,
        CREAM
    );

    char score_text[80];

    snprintf(
        score_text,
        sizeof(score_text),
        "LEVEL %d       SCORE %d",
        game->level,
        game->score
    );

    int score_width = MeasureText(score_text, 22);

    DrawText(
        score_text,
        (SCREEN_W - score_width) / 2,
        310,
        22,
        UI_GOLD
    );

    if (game->is_won) {

        button(
            (Rectangle){465, 380, 350, 55},
            "NEXT LEVEL",
            true
        );

        button(
            (Rectangle){465, 450, 350, 55},
            "REPLAY LEVEL",
            false
        );

    } else {

        button(
            (Rectangle){465, 410, 350, 55},
            "TRY AGAIN",
            true
        );
    }

    button(
        (Rectangle){465, 535, 350, 55},
        "MAIN MENU",
        false
    );
}

/* -------------------------------------------------
   RIDDLE SCREEN
------------------------------------------------- */

void draw_riddle_screen(
    int selected_answer,
    const char *feedback
)
{
    draw_background();

    title_text("THE ALCHEMIST'S RIDDLE");

    draw_panel((Rectangle){230, 180, 820, 400});

    const Riddle *riddle = &riddles[current_riddle];

    DrawText(
        riddle->question,
        300, 290, 25, WHITE
    );

    for (int i = 0; i < 4; i++) {

        Rectangle r = {
            330 + (i % 2) * 320.0f,
            375 + (i / 2) * 65.0f,
            280,
            50
        };

        bool hover = CheckCollisionPointRec(
            GetMousePosition(),
            r
        );

        Color fill = BG;

        if (selected_answer == i)
            fill = (Color){105, 82, 135, 255};
        else if (hover)
            fill = PANEL_LIGHT;

        DrawRectangleRounded(r, 0.18f, 10, fill);

        DrawRectangleRoundedLines(
            r, 0.18f, 10,
            (Color){111, 94, 143, 180}
        );

        DrawText(
            TextFormat(
                "%d. %s",
                i + 1,
                riddle->answers[i]
            ),
            (int)r.x + 20,
            (int)r.y + 15,
            19,
            CREAM
        );
    }

    if (feedback && feedback[0]) {

        int feedback_width = MeasureText(feedback, 19);

        DrawText(
            feedback,
            (SCREEN_W - feedback_width) / 2,
            525,
            19,
            UI_GOLD
        );
    }

    DrawText(
        "ANSWER CORRECTLY TO EARN FIVE EXTRA MOVES.",
        365, 600, 17, MUTED
    );

    button(
        (Rectangle){510, 645, 260, 45},
        "RETURN TO GAME",
        false
    );
}

/* -------------------------------------------------
   VIAL CLICK DETECTION
------------------------------------------------- */

int get_clicked_vial(const GameState *game)
{
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        return -1;

    int n = game->num_vials;

    float spacing = get_vial_spacing(n);
    float start_x = get_vial_start_x(n);

    for (int i = 0; i < n; i++) {

        Rectangle r = {
            start_x + i * (VIAL_W + spacing) - 8,
            VIAL_Y - 8,
            VIAL_W + 16,
            VIAL_H + 36
        };

        if (
            CheckCollisionPointRec(
                GetMousePosition(),
                r
            )
        ) {
            return i;
        }
    }

    return -1;
}

/* -------------------------------------------------
   CUTSCENES
------------------------------------------------- */

static void draw_caption(const char *text, int y)
{
    int font_size = 26;
    int max_width = 1100;
    int text_width = MeasureText(text, font_size);

    if (text_width <= max_width)
    {
        DrawText(
            text,
            (SCREEN_W - text_width) / 2,
            y,
            font_size,
            CREAM
        );
        return;
    }

    int length = (int)strlen(text);
    int split = -1;
    int best_distance = length;

    for (int i = 0; i < length; i++)
    {
        if (text[i] != ' ')
            continue;

        int distance = i - length / 2;

        if (distance < 0)
            distance = -distance;

        if (distance < best_distance) {
            best_distance = distance;
            split = i;
        }
    }

    if (split < 0)
    {
        DrawText(
            text,
            (SCREEN_W - text_width) / 2,
            y,
            font_size,
            CREAM
        );
        return;
    }

    char line1[256];

    snprintf(line1, sizeof(line1), "%.*s", split, text);

    const char *line2 = text + split + 1;

    DrawText(
        line1,
        (SCREEN_W - MeasureText(line1, font_size)) / 2,
        y,
        font_size,
        CREAM
    );

    DrawText(
        line2,
        (SCREEN_W - MeasureText(line2, font_size)) / 2,
        y + font_size + 6,
        font_size,
        CREAM
    );
}
    UIAction draw_cutscene(int cutscene, int page)
{
    if (cutscene < 0 || cutscene >= NUM_CUTSCENES)
        return UI_NONE;

    if (page < 0 || page >= CUTSCENE_PAGES)
        return UI_NONE;

    if (!cutscene_loaded[cutscene])
    {
        for (int i = 0; i < CUTSCENE_PAGES; i++)
        {
            char path[160];

            sprintf(
                path,
                "DrawnAssets/%s/%s_%02d.png",
                cutscene_folder[cutscene],
                cutscene_folder[cutscene],
                i + 1
            );

            cutscene_tex[cutscene][i] = LoadTexture(path);

            SetTextureFilter(
                cutscene_tex[cutscene][i],
                TEXTURE_FILTER_BILINEAR
            );
        }

        cutscene_loaded[cutscene] = true;
    }

    ClearBackground(BG);

    Texture2D texture = cutscene_tex[cutscene][page];

    float scale = 0.8f;
    float image_x = (SCREEN_W - texture.width * scale) / 2.0f;
    float image_y = 10.0f;

    DrawTextureEx(
        texture,
        (Vector2){image_x, image_y},
        0.0f,
        scale,
        WHITE
    );

    const char *caption = cutscene_text[cutscene][page];

    if (caption[0] != '\0')
        draw_caption(caption, 582);

    const char *counter = TextFormat(
        "%d / %d",
        page + 1,
        CUTSCENE_PAGES
    );

    DrawText(
        counter,
        (SCREEN_W - MeasureText(counter, 14)) / 2,
        703,
        14,
        MUTED
    );

    UIAction result = UI_NONE;

    if (
        page > 0 &&
        button((Rectangle){40, 655, 140, 40}, "BACK", false)
    ) {
        result = UI_CUTSCENE_PREV;
    }

    const char *next_label =
        (page == CUTSCENE_PAGES - 1) ? "BEGIN" : "NEXT";

    if (
        button((Rectangle){1100, 655, 140, 40}, next_label, true)
    ) {
        result = UI_CUTSCENE_NEXT;
    }

    if (
        button((Rectangle){1100, 25, 140, 40}, "SKIP", false)
    ) {
        result = UI_CUTSCENE_SKIP;
    }

    if (
        IsKeyPressed(KEY_RIGHT) ||
        IsKeyPressed(KEY_SPACE) ||
        IsKeyPressed(KEY_ENTER)
    ) {
        result = UI_CUTSCENE_NEXT;
    }

    if (page > 0 && IsKeyPressed(KEY_LEFT))
        result = UI_CUTSCENE_PREV;

    return result;
}

/* -------------------------------------------------
   MENU ACTIONS
------------------------------------------------- */

UIAction get_menu_action(void)
{
    float x = 465;
    float y = 280;
    float width = 350;
    float height = 58;
    float gap = 16;

    if (button((Rectangle){x, y, width, height}, "NEW GAME", true))
        return UI_NEW_GAME;

    if (
        button(
            (Rectangle){x, y + (height + gap), width, height},
            "CONTINUE",
            false
        )
    ) {
        return UI_CONTINUE;
    }

    if (
        button(
            (Rectangle){x, y + 2 * (height + gap), width, height},
            "INSTRUCTIONS",
            false
        )
    ) {
        return UI_INSTRUCTIONS;
    }

    if (
        button(
            (Rectangle){x, y + 3 * (height + gap), width, height},
            "EXIT",
            false
        )
    ) {
        return UI_EXIT;
    }

    return UI_NONE;
}

/* -------------------------------------------------
   GAME ACTIONS
------------------------------------------------- */

UIAction get_game_action(void)
{
    float bx = 179;
    float by = 565;
    float button_width = 170;
    float button_height = 55;
    float gap = 18;

    if (
        button(
            (Rectangle){bx, by, button_width, button_height},
            "HINT",
            false
        )
    ) {
        return UI_HINT;
    }

    if (
        button(
            (Rectangle){bx + (button_width + gap), by, button_width, button_height},
            "UNDO",
            false
        )
    ) {
        return UI_UNDO;
    }

    if (
        button(
            (Rectangle){bx + 2 * (button_width + gap), by, button_width, button_height},
            "POWER-UP",
            true
        )
    ) {
        return UI_POWERUP;
    }

    if (
        button(
            (Rectangle){bx + 3 * (button_width + gap), by, button_width, button_height},
            "RESTART",
            false
        )
    ) {
        return UI_RESTART;
    }

    if (
        button(
            (Rectangle){bx + 4 * (button_width + gap), by, button_width, button_height},
            "MENU",
            false
        )
    ) {
        return UI_MENU;
    }

    return UI_NONE;
}

/* -------------------------------------------------
   END SCREEN ACTIONS
------------------------------------------------- */

UIAction get_end_action(bool won)
{
    if (won) {

        if (
            button(
                (Rectangle){465, 380, 350, 55},
                "NEXT LEVEL",
                true
            )
        ) {
            return UI_NEXT_LEVEL;
        }

        if (
            button(
                (Rectangle){465, 450, 350, 55},
                "REPLAY LEVEL",
                false
            )
        ) {
            return UI_RESTART;
        }

    } else {

        if (
            button(
                (Rectangle){465, 410, 350, 55},
                "TRY AGAIN",
                true
            )
        ) {
            return UI_RESTART;
        }
    }

    if (
        button(
            (Rectangle){465, 535, 350, 55},
            "MAIN MENU",
            false
        )
    ) {
        return UI_MENU;
    }

    return UI_NONE;
}

/* -------------------------------------------------
   RIDDLE ACTIONS
------------------------------------------------- */

UIAction get_riddle_action(int *selected_answer)
{
    const Rectangle answers[4] = {
        {330, 375, 280, 50},
        {650, 375, 280, 50},
        {330, 440, 280, 50},
        {650, 440, 280, 50}
    };

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {

        for (int i = 0; i < 4; i++) {

            if (
                CheckCollisionPointRec(
                    GetMousePosition(),
                    answers[i]
                )
            ) {

                *selected_answer = i;

                return (
                    i == riddles[current_riddle].correct_answer
                )
                    ? UI_CONFIRM_RIDDLE
                    : UI_RIDDLE_WRONG;
            }
        }
    }

    if (
        button(
            (Rectangle){510, 645, 260, 45},
            "RETURN TO GAME",
            false
        )
    ) {
        return UI_SKIP_RIDDLE;
    }

    return UI_NONE;
}
