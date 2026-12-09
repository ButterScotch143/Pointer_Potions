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
    UI_STORY_NEXT,   // I added these
    UI_STORY_SKIP,

    UI_CUTSCENE_PREV,
    UI_CUTSCENE_NEXT,
    UI_CUTSCENE_SKIP
} UIAction;

#define CUTSCENE_PAGES 5

void unload_title_art(void);
void select_random_riddle(void);
void draw_main_menu(void);
void draw_instructions(void);
void draw_game_screen(const GameState *game, int selected_vial,
                    int hint_from, int hint_to, const char *message,
                    float animation_progress, int anim_from, int anim_to);
void draw_end_screen(const GameState *game);
void draw_riddle_screen(int selected_answer, const char *feedback);
int get_clicked_vial(const GameState *game);
UIAction get_menu_action(void);
UIAction draw_cutscene(int page);
UIAction get_game_action(void);
UIAction get_end_action(bool won);
UIAction get_riddle_action(int *selected_answer);

//for the storyline
void init_story_assets(void);
void unload_story_assets(void);
void draw_story_screen(int slideIndex, int visibleChars);
int get_story_slide_count(void);
int get_story_slide_text_length(int slideIndex);
UIAction get_story_action(void);

#endif
