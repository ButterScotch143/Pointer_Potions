#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>
#include "game.h"

bool save_game_state(const GameState *game, const char *filename);
bool load_game_state(GameState *game, const char *filename);
void record_highscore(const char *player_name, int score);

#endif
