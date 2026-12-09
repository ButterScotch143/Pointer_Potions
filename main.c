#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "raylib.h"
#include "game.h"
#include "ui.h"
#include "storage.h"
#include "host.h"

typedef enum {
    SCREEN_MENU,
    SCREEN_INSTRUCTIONS,
    SCREEN_CUTSCENE,
    SCREEN_GAME,
    SCREEN_END,
    SCREEN_RIDDLE
} ScreenState;

int main(void)
{
    const int screenWidth = 1280;
    const int screenHeight = 720;

    const char *saveFile = "pointer_potions.save";

    srand(time(NULL));

    InitWindow(screenWidth, screenHeight, "Pointer Potions: Alchemy Lab");
    SetTargetFPS(60);

    GameState game;
    UndoState undo = {0};

    ScreenState screen = SCREEN_MENU;

    int cutscenePage = 0;
    bool finaleCutscene = false;

    int selectedVial = -1;
    int hintFrom = -1;
    int hintTo = -1;

    int animFrom = -1;
    int animTo = -1;

    int selectedAnswer = -1;
    int riddleGuessesLeft = 2;

    float animTimer = 0.0f;
    const float animDuration = 0.42f;

    char message[128] = "Welcome to the Alchemy Lab!";
    char riddleFeedback[96] = "";

    init_game(&game, 1);

    HostActor gameHost;
    init_host(&gameHost, 20, 495);
    set_host_reaction(&gameHost, HOST_IDLE, "Let's sort these potions!");

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        if (screen == SCREEN_GAME)
        {
            update_host(&gameHost, dt);
        }

        // Pour animation
        if (screen == SCREEN_GAME && animTimer > 0)
        {
            animTimer -= dt;

            if (animTimer <= 0)
            {
                animTimer = 0;

                if (make_move(&game, animFrom, animTo))
                {
                    strcpy(message, "Potion transferred!");

                    if (game.is_won)
                    {
                        set_host_reaction(&gameHost, HOST_VICTORY, "Magnificent! All potions sorted!");
                    }
                    else if (game.is_game_over)
                    {
                        set_host_reaction(&gameHost, HOST_WORRIED, "Oh no, out of moves!");
                    }
                    else if (game.moves_remaining <= 3)
                    {
                        set_host_reaction(&gameHost, HOST_WORRIED, "Hurry! Very few moves left!");
                    }
                    else
                    {
                        set_host_reaction(&gameHost, HOST_HAPPY, "Great pour!");
                    }

                    save_game_state(&game, saveFile);

                    if (game.is_game_over)
                    {
                        screen = SCREEN_END;
                    }
                }

                selectedVial = -1;
                hintFrom = -1;
                hintTo = -1;

                animFrom = -1;
                animTo = -1;
            }
        }

        BeginDrawing();

        // Main menu
        if (screen == SCREEN_MENU)
        {
            draw_main_menu();

            UIAction action = get_menu_action();

            if (action == UI_NEW_GAME)
            {
                init_game(&game, 1);
                memset(&undo, 0, sizeof(undo));

                selectedVial = -1;
                hintFrom = -1;
                hintTo = -1;
                cutscenePage = 0;

                strcpy(message, "Select a source vial, then a destination.");
                set_host_reaction(&gameHost, HOST_IDLE, "Let's sort these potions!");

                screen = SCREEN_CUTSCENE;
            }
            else if (action == UI_CONTINUE)
            {
                if (load_game_state(&game, saveFile))
                {
                    memset(&undo, 0, sizeof(undo));

                    selectedVial = -1;
                    hintFrom = -1;
                    hintTo = -1;

                    strcpy(message, "Saved game loaded.");
                    set_host_reaction(&gameHost, HOST_HAPPY, "Welcome back to the lab!");

                    if (game.is_game_over)
                        screen = SCREEN_END;
                    else
                        screen = SCREEN_GAME;
                }
                else
                {
                    strcpy(message, "No saved game found. Start a new game.");
                }
            }
            else if (action == UI_INSTRUCTIONS)
            {
                screen = SCREEN_INSTRUCTIONS;
            }
            else if (action == UI_EXIT)
            {
                break;
            }
        }

        // Instructions
        else if (screen == SCREEN_INSTRUCTIONS)
        {
            draw_instructions();

            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                Rectangle backButton = {490, 615, 300, 54};

                if (CheckCollisionPointRec(GetMousePosition(), backButton))
                {
                    screen = SCREEN_MENU;
                }
            }
        }

        // Intro cutscene
        else if (screen == SCREEN_CUTSCENE)
        {
            UIAction action = draw_cutscene(cutscenePage, finaleCutscene);

            if (action == UI_CUTSCENE_NEXT)
            {
                cutscenePage++;
                if (cutscenePage >= CUTSCENE_PAGES)
                {
                    set_host_reaction(&gameHost, HOST_IDLE, "Let's sort these potions!");
                    screen = SCREEN_GAME;
                }
            }
            else if (action == UI_CUTSCENE_PREV)
            {
                if (cutscenePage > 0) cutscenePage--;
            }
            else if (action == UI_CUTSCENE_SKIP)
            {
                set_host_reaction(&gameHost, HOST_IDLE, "Let's sort these potions!");
                screen = SCREEN_GAME;
            }
        }

        // Game screen
        else if (screen == SCREEN_GAME)
        {
            float animationProgress = 0;

            if (animTimer > 0)
            {
                animationProgress = 1.0f - animTimer / animDuration;
            }

            draw_game_screen(
                &game,
                selectedVial,
                hintFrom,
                hintTo,
                message,
                animationProgress,
                animFrom,
                animTo
            );

            // Do not accept another move while pouring
            if (animTimer <= 0)
            {
                UIAction action = get_game_action();

                bool actionHandled = false;

                // Hint
                if (action == UI_HINT)
                {
                    actionHandled = true;

                    if (game.hints_remaining > 0 &&
                        get_hint(&game, &hintFrom, &hintTo))
                    {
                        game.hints_remaining--;

                        snprintf(
                            message,
                            sizeof(message),
                            "Hint: pour vial %d into vial %d.",
                            hintFrom + 1,
                            hintTo + 1
                        );
                        set_host_reaction(&gameHost, HOST_HAPPY, "Here's an alchemical tip!");
                    }
                    else
                    {
                        strcpy(message, "No hints or valid moves available.");
                        set_host_reaction(&gameHost, HOST_WORRIED, "No hints left!");
                    }
                }

                // Undo
                else if (action == UI_UNDO)
                {
                    actionHandled = true;

                    if (undo_move(&game, &undo))
                    {
                        strcpy(message, "Last move reversed.");
                        set_host_reaction(&gameHost, HOST_IDLE, "Rewinding time! Try again.");

                        selectedVial = -1;
                        hintFrom = -1;
                        hintTo = -1;

                        save_game_state(&game, saveFile);
                    }
                    else
                    {
                        strcpy(message, "There is no move to undo.");
                    }
                }

                // Power-up
                else if (action == UI_POWERUP)
                {
                    actionHandled = true;

                    if (game.powerups_remaining > 0)
                    {
                        selectedAnswer = -1;
                        riddleGuessesLeft = 2;
                        riddleFeedback[0] = '\0';

                        select_random_riddle();
                        screen = SCREEN_RIDDLE;
                    }
                    else
                    {
                        strcpy(message, "No more power-ups remaining in this level");
                        set_host_reaction(&gameHost, HOST_WORRIED, "No power-ups left!");
                    }
                }

                // Restart
                else if (action == UI_RESTART)
                {
                    actionHandled = true;

                    int level = game.level;

                    init_game(&game, level);
                    memset(&undo, 0, sizeof(undo));

                    selectedVial = -1;
                    hintFrom = -1;
                    hintTo = -1;

                    strcpy(message, "Level restarted.");
                    set_host_reaction(&gameHost, HOST_IDLE, "Fresh start! Let's sort!");

                    save_game_state(&game, saveFile);
                }

                // Return to menu
                else if (action == UI_MENU)
                {
                    actionHandled = true;

                    save_game_state(&game, saveFile);

                    selectedVial = -1;
                    hintFrom = -1;
                    hintTo = -1;

                    screen = SCREEN_MENU;
                }

                // Select vials
                if (!actionHandled && screen == SCREEN_GAME)
                {
                    int clicked = get_clicked_vial(&game);

                    if (clicked >= 0)
                    {
                        hintFrom = -1;
                        hintTo = -1;

                        if (selectedVial == -1)
                        {
                            if (game.vials[clicked].top_idx >= 0)
                            {
                                selectedVial = clicked;

                                snprintf(
                                    message,
                                    sizeof(message),
                                    "Vial %d selected.",
                                    clicked + 1
                                );
                            }
                            else
                            {
                                strcpy(message, "Choose a vial containing potion first.");
                                set_host_reaction(&gameHost, HOST_IDLE, "Pick a vial with potion!");
                            }
                        }
                        else if (selectedVial == clicked)
                        {
                            selectedVial = -1;
                            strcpy(message, "Selection cleared.");
                        }
                        else if (is_valid_move(&game, selectedVial, clicked))
                        {
                            save_undo_state(&game, &undo);

                            animFrom = selectedVial;
                            animTo = clicked;

                            animTimer = animDuration;

                            strcpy(message, "Pouring potion...");
                        }
                        else
                        {
                            selectedVial = clicked;

                            snprintf(
                                message,
                                sizeof(message),
                                "Invalid target. Vial %d selected instead.",
                                clicked + 1
                            );
                            set_host_reaction(&gameHost, HOST_WORRIED, "Colors must match!");
                        }
                    }
                }
            }

            // Draw host LAST so the wizard & speech bubble render in front of all buttons
            draw_host(&gameHost);
        }

        // Riddle screen
        else if (screen == SCREEN_RIDDLE)
        {
            draw_riddle_screen(selectedAnswer, riddleFeedback);

            UIAction action = get_riddle_action(&selectedAnswer);

            if (action == UI_CONFIRM_RIDDLE)
            {
                grant_powerup(&game);

                strcpy(riddleFeedback, "Correct! You earned five extra moves.");
                strcpy(message, "Alchemy riddle solved: +5 moves!");
                set_host_reaction(&gameHost, HOST_HAPPY, "Brilliant! +5 extra moves!");

                selectedVial = -1;

                save_game_state(&game, saveFile);

                screen = SCREEN_GAME;
            }
            else if (action == UI_RIDDLE_WRONG)
            {
                riddleGuessesLeft--;

                if (riddleGuessesLeft > 0)
                {
                    snprintf(
                        riddleFeedback,
                        sizeof(riddleFeedback),
                        "Incorrect! You have %d chance left.",
                        riddleGuessesLeft
                    );
                }
                else
                {
                    game.powerups_remaining--;
                    save_game_state(&game, saveFile);

                    snprintf(
                        message,
                        sizeof(message),
                        "Riddle failed! No power-up earned (%d attempts left).",
                        game.powerups_remaining
                    );
                    set_host_reaction(&gameHost, HOST_WORRIED, "Tough riddle! Keep going!");

                    selectedAnswer = -1;
                    screen = SCREEN_GAME;
                }
            }
            else if (action == UI_SKIP_RIDDLE)
            {
                game.powerups_remaining--;
                save_game_state(&game, saveFile);

                snprintf(
                    message,
                    sizeof(message),
                    "Riddle abandoned! (%d attempts left)",
                    game.powerups_remaining
                );
                set_host_reaction(&gameHost, HOST_IDLE, "Back to sorting potions!");

                selectedAnswer = -1;
                screen = SCREEN_GAME;
            }
        }

        // End screen
        else if (screen == SCREEN_END)
        {
            draw_end_screen(&game);

            UIAction action = get_end_action(game.is_won);

            if (action == UI_RESTART)
            {
                int level = game.level;

                init_game(&game, level);
                memset(&undo, 0, sizeof(undo));

                selectedVial = -1;
                hintFrom = -1;
                hintTo = -1;

                strcpy(message, "Level restarted.");
                set_host_reaction(&gameHost, HOST_IDLE, "Let's try this level again!");

                save_game_state(&game, saveFile);

                screen = SCREEN_GAME;
            }
            else if (action == UI_NEXT_LEVEL && game.is_won)
            {
                int nextLevel = game.level + 1;

                if (nextLevel > MAX_LEVELS)
                {
                    nextLevel = 1;
                }

                init_game(&game, nextLevel);
                memset(&undo, 0, sizeof(undo));

                selectedVial = -1;
                hintFrom = -1;
                hintTo = -1;

                strcpy(message, "New level started!");
                set_host_reaction(&gameHost, HOST_HAPPY, "Onward to the next mixture!");

                save_game_state(&game, saveFile);

                if (nextLevel == MAX_LEVELS)
                {
                    finaleCutscene = true;
                    cutscenePage = 0;
                    screen = SCREEN_CUTSCENE;
                }
                else
                {
                    screen = SCREEN_GAME;
                }
            }
            else if (action == UI_MENU)
            {
                save_game_state(&game, saveFile);

                selectedVial = -1;

                screen = SCREEN_MENU;
            }
        }

        EndDrawing();
    }

    // Save before closing
    save_game_state(&game, saveFile);

    unload_asset_art();

    CloseWindow();

    return 0;
}