#ifndef UI_H
#define UI_H

#include "raylib.h"
#include "game.h"

typedef enum {
    UI_NONE,
    UI_NEW_GAME,
    UI_CONTINUE,
    UI_INSTRUCTIONS,
    UI_EXIT,
    UI_BACK,
    UI_HINT,
    UI_UNDO,
    UI_POWERUP,
    UI_RESTART,
    UI_MENU,
    UI_NEXT_LEVEL,
    UI_CONFIRM_RIDDLE,
    UI_SKIP_RIDDLE,
    UI_RIDDLE_WRONG,
    UI_CUTSCENE_PREV,
    UI_CUTSCENE_NEXT,
    UI_CUTSCENE_SKIP
} UIAction;

#define CUTSCENE_PAGES 5
#define CUTSCENE_INTRO 0
#define CUTSCENE_FINALE 1
#define NUM_CUTSCENES 2

void unloadTitleArt(void);
void selectRandomRiddle(void);
void drawMainMenu(void);
void drawInstructions(void);
void drawGameScreen(const GameState *game, int selected_vial,
                    int hint_from, int hint_to, const char *message,
                    float animation_progress, int anim_from, int anim_to);
void drawEndScreen(const GameState *game);
void drawRiddleScreen(int selected_answer, const char *feedback);
int getClickedVial(const GameState *game);
UIAction getMenuAction(void);
UIAction drawCutscene(int cutscene, int page);
UIAction getGameAction(void);
UIAction getEndAction(bool won);
UIAction getRiddleAction(int *selected_answer);

#endif
