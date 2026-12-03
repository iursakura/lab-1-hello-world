#ifndef SAVE_H
#define SAVE_H

#include "config.h"
#include "player.h"
#include "utils.h"

/* Сохранение и загрузка в текстовом формате (fprintf / fscanf_s) */
int save_game_text(struct Player* player, const struct GameTime* game_time, const char* filename);
int load_game_text(struct Player** player, struct GameTime* game_time, const char* filename);

#endif /* SAVE_H */
