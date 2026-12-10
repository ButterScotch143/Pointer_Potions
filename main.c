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

// --------------------------------------------------
// SOUND EFFECT FUNCTION
// --------------------------------------------------

static void play_effect(Sound sound, bool loaded, float *duck_timer)
{
    if (!loaded || !duck_timer)
        return;

    float duration = 0.0f;

    if (sound.stream.sampleRate > 0)
    {
        duration =
            (float)sound.frameCount /
            (float)sound.stream.sampleRate;
    }

    float required_time = duration + 0.20f;

    if (required_time > *duck_timer)
        *duck_timer = required_time;

    PlaySound(sound);
}

int main(void)
{
    const int screenWidth = 1280;
    const int screenHeight = 720;

    const char *saveFile = "pointer_potions.save";

    // BACKGROUND MUSIC
    const char *menu_music_path = "resources/menu_music.mp3";
    const char *cutscene_music_path = "resources/cutscene_music.mp3";
    const char *game_music_path = "resources/game_music.mp3";

    // SOUND EFFECTS
    const char *power_up_path = "resources/power_up.mp3";
    const char *few_moves_path = "resources/few_moves.mp3";
    const char *extra_moves_path = "resources/extra_moves.mp3";
    const char *level_complete_path = "resources/level_complete.mp3";
    const char *invalid_pour_path = "resources/invalid_pour.mp3";
    const char *great_pour_path = "resources/great_pour.mp3";

    srand(time(NULL));

    InitWindow(screenWidth, screenHeight, "Pointer Potions: Alchemy Lab");
    SetTargetFPS(60);

    // --------------------------------------------------
    // AUDIO INITIALIZATION
    // --------------------------------------------------

    bool audio_initialized = false;

    bool menu_music_loaded = false;
    bool cutscene_music_loaded = false;
    bool game_music_loaded = false;

    bool menu_music_active = false;
    bool cutscene_music_active = false;
    bool game_music_active = false;

    Music menu_music = {0};
    Music cutscene_music = {0};
    Music game_music = {0};

    // SOUND LOADING STATUS

    bool power_up_loaded = false;
    bool few_moves_loaded = false;
    bool extra_moves_loaded = false;
    bool level_complete_loaded = false;
    bool invalid_pour_loaded = false;
    bool great_pour_loaded = false;

    // SOUND OBJECTS

    Sound power_up_sound = {0};
    Sound few_moves_sound = {0};
    Sound extra_moves_sound = {0};
    Sound level_complete_sound = {0};
    Sound invalid_pour_sound = {0};
    Sound great_pour_sound = {0};

    // SOUND CONTROL

    bool few_moves_sound_played = false;

    bool extra_moves_sound_pending = false;
    float extra_moves_sound_timer = 0.0f;

    // GREAT POUR SOUND CONTROL

    int great_pour_counter = 0;
    const int great_pour_interval = 3;

    bool great_pour_playing = false;
    float great_pour_playing_timer = 0.0f;

    // ONWARDS SOUND CONTROL

    bool onwards_sound_pending = false;
    float onwards_sound_timer = 0.0f;

    // MUSIC DUCKING

    const float music_normal_volume = 0.30f;
    const float music_ducked_volume = 0.08f;

    float music_current_volume = music_normal_volume;
    float music_target_volume = music_normal_volume;

    float sound_ducking_timer = 0.0f;

    #define RESET_SOUND_STATE() do { \
    few_moves_sound_played = false; \
    great_pour_counter = 0; \
    onwards_sound_pending = false; \
    onwards_sound_timer = 0.0f; \
    great_pour_playing = false; \
    great_pour_playing_timer = 0.0f; \
    extra_moves_sound_pending = false; \
    extra_moves_sound_timer = 0.0f; \
    } while (0)

    InitAudioDevice();

    audio_initialized = IsAudioDeviceReady();

    if (audio_initialized)
    {
        // MENU MUSIC

        if (FileExists(menu_music_path))
        {
            menu_music = LoadMusicStream(menu_music_path);

            menu_music_loaded =
                (menu_music.stream.buffer != NULL);

            if (menu_music_loaded)
            {
                menu_music.looping = true;
                SetMusicVolume(menu_music, music_normal_volume);

                printf("Menu music loaded.\n");
            }
            else
            {
                printf("Menu music failed to load.\n");
            }
        }
        else
        {
            printf("Menu music not found: %s\n", menu_music_path);
        }

        // CUTSCENE MUSIC

        if (FileExists(cutscene_music_path))
        {
            cutscene_music = LoadMusicStream(cutscene_music_path);

            cutscene_music_loaded =
                (cutscene_music.stream.buffer != NULL);

            if (cutscene_music_loaded)
            {
                cutscene_music.looping = true;
                SetMusicVolume(cutscene_music, music_normal_volume);

                printf("Cutscene music loaded.\n");
            }
            else
            {
                printf("Cutscene music failed to load.\n");
            }
        }
        else
        {
            printf("Cutscene music not found: %s\n",
                   cutscene_music_path);
        }

        // IN-GAME MUSIC

        if (FileExists(game_music_path))
        {
            game_music = LoadMusicStream(game_music_path);

            game_music_loaded =
                (game_music.stream.buffer != NULL);

            if (game_music_loaded)
            {
                game_music.looping = true;
                SetMusicVolume(game_music, music_normal_volume);

                printf("In-game music loaded.\n");
            }
            else
            {
                printf("In-game music failed to load.\n");
            }
        }
        else
        {
            printf("In-game music not found: %s\n", game_music_path);
        }

        // POWER-UP SOUND

        if (FileExists(power_up_path))
        {
            power_up_sound = LoadSound(power_up_path);

            power_up_loaded =
                (power_up_sound.stream.buffer != NULL);

            printf(power_up_loaded ?
                   "Power-up sound loaded.\n" :
                   "Power-up sound failed to load.\n");
        }
        else
        {
            printf("Power-up sound not found: %s\n", power_up_path);
        }

        // FEW MOVES SOUND

        if (FileExists(few_moves_path))
        {
            few_moves_sound = LoadSound(few_moves_path);

            few_moves_loaded =
                (few_moves_sound.stream.buffer != NULL);

            printf(few_moves_loaded ?
                   "Few moves sound loaded.\n" :
                   "Few moves sound failed to load.\n");
        }
        else
        {
            printf("Few moves sound not found: %s\n", few_moves_path);
        }

        // EXTRA MOVES SOUND

        if (FileExists(extra_moves_path))
        {
            extra_moves_sound = LoadSound(extra_moves_path);

            extra_moves_loaded =
                (extra_moves_sound.stream.buffer != NULL);

            printf(extra_moves_loaded ?
                   "Extra moves sound loaded.\n" :
                   "Extra moves sound failed to load.\n");
        }
        else
        {
            printf("Extra moves sound not found: %s\n",
                   extra_moves_path);
        }

        // LEVEL COMPLETE SOUND

        if (FileExists(level_complete_path))
        {
            level_complete_sound = LoadSound(level_complete_path);

            level_complete_loaded =
                (level_complete_sound.stream.buffer != NULL);

            printf(level_complete_loaded ?
                   "Level complete sound loaded.\n" :
                   "Level complete sound failed to load.\n");
        }
        else
        {
            printf("Level complete sound not found: %s\n",
                   level_complete_path);
        }

        // INVALID POUR SOUND

        if (FileExists(invalid_pour_path))
        {
            invalid_pour_sound = LoadSound(invalid_pour_path);

            invalid_pour_loaded =
                (invalid_pour_sound.stream.buffer != NULL);

            printf(invalid_pour_loaded ?
                   "Invalid pour sound loaded.\n" :
                   "Invalid pour sound failed to load.\n");
        }
        else
        {
            printf("Invalid pour sound not found: %s\n",
                   invalid_pour_path);
        }

        // GREAT POUR SOUND

        if (FileExists(great_pour_path))
        {
            great_pour_sound = LoadSound(great_pour_path);

            great_pour_loaded =
                (great_pour_sound.stream.buffer != NULL);

            printf(great_pour_loaded ?
                   "Great pour sound loaded.\n" :
                   "Great pour sound failed to load.\n");
        }
        else
        {
            printf("Great pour sound not found: %s\n",
                   great_pour_path);
        }

        // SOUND VOLUMES

        if (power_up_loaded)
            SetSoundVolume(power_up_sound, 0.80f);

        if (few_moves_loaded)
            SetSoundVolume(few_moves_sound, 0.80f);

        if (extra_moves_loaded)
            SetSoundVolume(extra_moves_sound, 0.80f);

        if (level_complete_loaded)
            SetSoundVolume(level_complete_sound, 0.85f);

        if (invalid_pour_loaded)
            SetSoundVolume(invalid_pour_sound, 0.75f);

        if (great_pour_loaded)
            SetSoundVolume(great_pour_sound, 0.75f);
    }
    else
    {
        printf("Audio device initialization failed.\n");
    }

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

        // BACKGROUND MUSIC DUCKING

        if (sound_ducking_timer > 0.0f)
        {
            sound_ducking_timer -= dt;

            if (sound_ducking_timer < 0.0f)
                sound_ducking_timer = 0.0f;
        }

        if (sound_ducking_timer > 0.0f)
            music_target_volume = music_ducked_volume;
        else
            music_target_volume = music_normal_volume;

        // SMOOTH MUSIC VOLUME TRANSITION

        float volume_speed = 1.5f * dt;

        if (music_current_volume < music_target_volume)
        {
            music_current_volume += volume_speed;

            if (music_current_volume > music_target_volume)
                music_current_volume = music_target_volume;
        }
        else if (music_current_volume > music_target_volume)
        {
            music_current_volume -= volume_speed;

            if (music_current_volume < music_target_volume)
                music_current_volume = music_target_volume;
        }

        // MUSIC SCREEN GROUPS

        bool on_menu_group =
            (screen == SCREEN_MENU ||
             screen == SCREEN_INSTRUCTIONS);

        bool on_cutscene_group =
            (screen == SCREEN_CUTSCENE);

        bool on_game_group =
            (screen == SCREEN_GAME ||
             screen == SCREEN_END ||
             screen == SCREEN_RIDDLE);

        // MENU MUSIC

        if (menu_music_loaded)
        {
            if (on_menu_group)
            {
                if (!menu_music_active)
                {
                    StopMusicStream(menu_music);
                    PlayMusicStream(menu_music);

                    menu_music_active = true;
                }

                UpdateMusicStream(menu_music);
                SetMusicVolume(menu_music, music_current_volume);
            }
            else if (menu_music_active)
            {
                PauseMusicStream(menu_music);
                menu_music_active = false;
            }
        }

        // CUTSCENE MUSIC

        if (cutscene_music_loaded)
        {
            if (on_cutscene_group)
            {
                if (!cutscene_music_active)
                {
                    StopMusicStream(cutscene_music);
                    PlayMusicStream(cutscene_music);

                    cutscene_music_active = true;
                }

                UpdateMusicStream(cutscene_music);
                SetMusicVolume(cutscene_music, music_current_volume);
            }
            else if (cutscene_music_active)
            {
                PauseMusicStream(cutscene_music);
                cutscene_music_active = false;
            }
        }

        // IN-GAME MUSIC

        if (game_music_loaded)
        {
            if (on_game_group)
            {
                if (!game_music_active)
                {
                    StopMusicStream(game_music);
                    PlayMusicStream(game_music);

                    game_music_active = true;
                }

                UpdateMusicStream(game_music);
                SetMusicVolume(game_music, music_current_volume);
            }
            else if (game_music_active)
            {
                PauseMusicStream(game_music);
                game_music_active = false;
            }
        }

        // GREAT POUR PLAYBACK TIMER

        if (great_pour_playing)
        {
            great_pour_playing_timer -= dt;

            if (great_pour_playing_timer <= 0.0f)
            {
                great_pour_playing = false;
                great_pour_playing_timer = 0.0f;
            }
        }

        // ONWARDS SOUND QUEUE

        if (onwards_sound_pending)
        {
            onwards_sound_timer -= dt;

            if (onwards_sound_timer <= 0.0f)
            {
                // STOP GREAT POUR BEFORE ONWARDS

                if (great_pour_playing && great_pour_loaded)
                {
                    StopSound(great_pour_sound);
                    great_pour_playing = false;
                    great_pour_playing_timer = 0.0f;
                }

                play_effect(
                    level_complete_sound,
                    level_complete_loaded,
                    &sound_ducking_timer
                );

                onwards_sound_pending = false;
                onwards_sound_timer = 0.0f;
            }
        }

        // DELAYED EXTRA MOVES SOUND

        if (extra_moves_sound_pending)
        {
            extra_moves_sound_timer -= dt;

            if (extra_moves_sound_timer <= 0.0f)
            {
                play_effect(
                    extra_moves_sound,
                    extra_moves_loaded,
                    &sound_ducking_timer
                );

                extra_moves_sound_pending = false;
                extra_moves_sound_timer = 0.0f;
            }
        }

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

                    // GREAT POUR SOUND
                    // PLAYS EVERY THREE SUCCESSFUL POURS
                    // BUT SKIPS THE LAST ONE WHEN THE GAME IS WON

                    if (!game.is_won && !onwards_sound_pending)
                    {
                        great_pour_counter++;

                        if (great_pour_counter >= great_pour_interval)
                        {
                            if (great_pour_loaded)
                            {
                                play_effect(
                                    great_pour_sound,
                                    great_pour_loaded,
                                    &sound_ducking_timer
                                );

                                great_pour_playing = true;

                                great_pour_playing_timer =
                                    (float)great_pour_sound.frameCount /
                                    (float)great_pour_sound.stream.sampleRate;
                            }

                            great_pour_counter = 0;
                        }
                    }

                    // FEW MOVES WARNING

                    if (game.moves_remaining <= 3 &&
                        !game.is_won &&
                        !few_moves_sound_played)
                    {
                        play_effect(
                            few_moves_sound,
                            few_moves_loaded,
                            &sound_ducking_timer
                        );

                        few_moves_sound_played = true;
                    }

                    // LEVEL COMPLETE SOUND

                    if (game.is_won)
                    {
                        // CANCEL GREAT POUR

                        great_pour_counter = 0;

                        if (great_pour_playing && great_pour_loaded)
                        {
                            StopSound(great_pour_sound);
                            great_pour_playing = false;
                            great_pour_playing_timer = 0.0f;
                        }

                        // QUEUE ONWARDS SOUND

                        onwards_sound_pending = true;
                        onwards_sound_timer = 0.5f;
                    }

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
                finaleCutscene = false;

                RESET_SOUND_STATE();
                sound_ducking_timer = 0.0f;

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

                    RESET_SOUND_STATE();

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
            int currentCutscene = finaleCutscene
        ? CUTSCENE_FINALE
        : CUTSCENE_INTRO;

        UIAction action = draw_cutscene(
        currentCutscene,
        cutscenePage
        );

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

                    RESET_SOUND_STATE();

                    save_game_state(&game, saveFile);
                }

                // Return to menu
                else if (action == UI_MENU)
                {
                    actionHandled = true;

                    save_game_state(&game, saveFile);

                    RESET_SOUND_STATE();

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
                            int sourceTop = game.vials[selectedVial].top_idx;
                            int targetTop = game.vials[clicked].top_idx;

                            if (sourceTop >= 0 && targetTop >= 0 &&
                                game.vials[selectedVial].slots[sourceTop] !=
                                game.vials[clicked].slots[targetTop])
                            {
                                play_effect(
                                    invalid_pour_sound,
                                    invalid_pour_loaded,
                                    &sound_ducking_timer
                                );
                            }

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

                play_effect(
                    power_up_sound,
                    power_up_loaded,
                    &sound_ducking_timer
                );

                extra_moves_sound_pending = true;
                extra_moves_sound_timer = 0.65f;

                if (game.moves_remaining > 3)
                    few_moves_sound_played = false;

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

                RESET_SOUND_STATE();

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

                RESET_SOUND_STATE();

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

                RESET_SOUND_STATE();

                selectedVial = -1;

                screen = SCREEN_MENU;
            }
        }

        EndDrawing();
    }

    // Save before closing
    save_game_state(&game, saveFile);

    unload_title_art();

    // STOP AND UNLOAD MUSIC

    if (menu_music_loaded)
    {
        StopMusicStream(menu_music);
        UnloadMusicStream(menu_music);
    }

    if (cutscene_music_loaded)
    {
        StopMusicStream(cutscene_music);
        UnloadMusicStream(cutscene_music);
    }

    if (game_music_loaded)
    {
        StopMusicStream(game_music);
        UnloadMusicStream(game_music);
    }

    // UNLOAD SOUND EFFECTS

    if (power_up_loaded)
        UnloadSound(power_up_sound);

    if (few_moves_loaded)
        UnloadSound(few_moves_sound);

    if (extra_moves_loaded)
        UnloadSound(extra_moves_sound);

    if (level_complete_loaded)
        UnloadSound(level_complete_sound);

    if (invalid_pour_loaded)
        UnloadSound(invalid_pour_sound);

    if (great_pour_loaded)
        UnloadSound(great_pour_sound);

    // CLOSE AUDIO DEVICE

    if (audio_initialized)
        CloseAudioDevice();

    CloseWindow();

    return 0;
}
