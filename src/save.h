#ifndef SAVE_H
#define SAVE_H

#include "config.h"
#include "player.h"
#include "utils.h"

/* Сохранение и загрузка в текстовом формате (fprintf / fscanf_s) */
int save_game_text(struct Player* player, const struct GameTime* game_time, const char* filename);
int load_game_text(struct Player** player, struct GameTime* game_time, const char* filename);

/* Вариант 9: Бинарная сериализация структур (fwrite / fread) */
int save_game_binary(struct Player* player, const struct GameTime* game_time, const char* filename);
int load_game_binary(struct Player** player, struct GameTime* game_time, const char* filename);

/* Сравнительная сводка размеров текстового и бинарного файлов на диске */
long file_size_bytes(const char* filename);
void save_print_comparison(const char* text_file, const char* bin_file);

#endif /* SAVE_H */
