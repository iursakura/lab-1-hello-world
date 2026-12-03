#include "save.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ==================== Текстовое сохранение (fprintf / fscanf_s) ==================== */

int save_game_text(struct Player* player, const struct GameTime* game_time, const char* filename) {
    if (player == NULL || game_time == NULL || filename == NULL) {
        return 0;
    }

    /* Обновляем суммарное реальное время сессии перед записью */
    player_update_playtime(player);

    FILE* f = NULL;
    if (fopen_s(&f, filename, "w") != 0 || f == NULL) {
        printf("Ошибка: не удалось открыть файл '%s' для сохранения!\n", filename);
        return 0;
    }

    fprintf(f, "%s\n", player->name);
    fprintf(f, "%d\n", (int)player->profession);
    fprintf(f, "%d %d %d %d %d %d %d\n",
        player->hp, player->max_hp,
        player->stamina, player->max_stamina,
        player->attack, player->defense,
        player->gold);

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        fprintf(f, "%d ", player->inventory[i]);
    }
    fprintf(f, "\n");

    fprintf(f, "%d %d\n", game_time->day, game_time->hour);

    fprintf(f, "%d %d %d %d %d %d %d %.2f %.2f\n",
        player->stats.steps_count,
        player->stats.resources_gathered,
        player->stats.heals_gathered,
        player->stats.monsters_defeated,
        player->stats.max_floor,
        player->stats.max_damage_dealt,
        player->stats.max_damage_taken,
        player->stats.min_floor_time_sec,
        player->stats.total_playtime_sec);

    fclose(f);
    printf("Текстовое сохранение записано в '%s'.\n", filename);
    return 1;
}

int load_game_text(struct Player** player, struct GameTime* game_time, const char* filename) {
    if (player == NULL || game_time == NULL || filename == NULL) {
        return 0;
    }

    FILE* f = NULL;
    if (fopen_s(&f, filename, "r") != 0 || f == NULL) {
        printf("Ошибка: файл сохранения '%s' не найден!\n", filename);
        return 0;
    }

    /* Читаем во временную структуру, чтобы при ошибке не повредить текущего игрока */
    struct Player temp;
    struct GameTime temp_time;
    int prof_int = 0;

    if (fscanf_s(f, "%31s", temp.name, (unsigned)MAX_PLAYER_NAME) != 1) {
        printf("Ошибка: файл сохранения '%s' повреждён (имя)!\n", filename);
        fclose(f);
        return 0;
    }

    if (fscanf_s(f, "%d", &prof_int) != 1 || prof_int < PROF_FARMER || prof_int > PROF_SCOUT) {
        printf("Ошибка: файл сохранения '%s' повреждён (профессия)!\n", filename);
        fclose(f);
        return 0;
    }
    temp.profession = (enum Profession)prof_int;

    if (fscanf_s(f, "%d %d %d %d %d %d %d",
            &temp.hp, &temp.max_hp,
            &temp.stamina, &temp.max_stamina,
            &temp.attack, &temp.defense,
            &temp.gold) != 7) {
        printf("Ошибка: файл сохранения '%s' повреждён (характеристики)!\n", filename);
        fclose(f);
        return 0;
    }

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (fscanf_s(f, "%d", &temp.inventory[i]) != 1) {
            printf("Ошибка: файл сохранения '%s' повреждён (инвентарь)!\n", filename);
            fclose(f);
            return 0;
        }
    }

    if (fscanf_s(f, "%d %d", &temp_time.day, &temp_time.hour) != 2) {
        printf("Ошибка: файл сохранения '%s' повреждён (время)!\n", filename);
        fclose(f);
        return 0;
    }

    if (fscanf_s(f, "%d %d %d %d %d %d %d %lf %lf",
            &temp.stats.steps_count,
            &temp.stats.resources_gathered,
            &temp.stats.heals_gathered,
            &temp.stats.monsters_defeated,
            &temp.stats.max_floor,
            &temp.stats.max_damage_dealt,
            &temp.stats.max_damage_taken,
            &temp.stats.min_floor_time_sec,
            &temp.stats.total_playtime_sec) != 9) {
        printf("Ошибка: файл сохранения '%s' повреждён (статистика)!\n", filename);
        fclose(f);
        return 0;
    }

    fclose(f);

    /* Освобождаем память текущего персонажа, если он был создан ранее */
    if (*player != NULL) {
        player_destroy(player);
    }

    struct Player* loaded = (struct Player*)malloc(sizeof(struct Player));
    if (loaded == NULL) {
        printf("Ошибка выделения памяти при загрузке персонажа!\n");
        return 0;
    }

    *loaded = temp;
    loaded->x = 0;
    loaded->y = 0;
    loaded->session_start = time(NULL);

    *player = loaded;
    *game_time = temp_time;

    printf("Профиль '%s' загружен из '%s'! Память выделена по адресу %p\n",
        loaded->name, filename, (void*)loaded);
    return 1;
}

/* ==================== Вариант 9: Бинарная сериализация (fwrite / fread) ==================== */

int save_game_binary(struct Player* player, const struct GameTime* game_time, const char* filename) {
    if (player == NULL || game_time == NULL || filename == NULL) {
        return 0;
    }

    player_update_playtime(player);

    FILE* f = NULL;
    if (fopen_s(&f, filename, "wb") != 0 || f == NULL) {
        printf("Ошибка: не удалось открыть файл '%s' для бинарного сохранения!\n", filename);
        return 0;
    }

    if (fwrite(player, sizeof(struct Player), 1, f) != 1 ||
        fwrite(game_time, sizeof(struct GameTime), 1, f) != 1) {
        printf("Ошибка: сбой записи в бинарный файл '%s'!\n", filename);
        fclose(f);
        return 0;
    }

    fclose(f);
    printf("Бинарное сохранение записано в '%s'.\n", filename);
    return 1;
}

int load_game_binary(struct Player** player, struct GameTime* game_time, const char* filename) {
    if (player == NULL || game_time == NULL || filename == NULL) {
        return 0;
    }

    FILE* f = NULL;
    if (fopen_s(&f, filename, "rb") != 0 || f == NULL) {
        printf("Ошибка: бинарный файл сохранения '%s' не найден!\n", filename);
        return 0;
    }

    struct Player temp;
    struct GameTime temp_time;

    if (fread(&temp, sizeof(struct Player), 1, f) != 1 ||
        fread(&temp_time, sizeof(struct GameTime), 1, f) != 1) {
        printf("Ошибка: бинарный файл сохранения '%s' повреждён!\n", filename);
        fclose(f);
        return 0;
    }

    fclose(f);

    if (*player != NULL) {
        player_destroy(player);
    }

    struct Player* loaded = (struct Player*)malloc(sizeof(struct Player));
    if (loaded == NULL) {
        printf("Ошибка выделения памяти при загрузке из бинарного файла!\n");
        return 0;
    }

    *loaded = temp;
    loaded->x = 0;
    loaded->y = 0;
    loaded->session_start = time(NULL);

    *player = loaded;
    *game_time = temp_time;

    printf("Профиль '%s' загружен из бинарного файла '%s'! Память выделена по адресу %p\n",
        loaded->name, filename, (void*)loaded);
    return 1;
}

long file_size_bytes(const char* filename) {
    if (filename == NULL) {
        return -1;
    }

    FILE* f = NULL;
    if (fopen_s(&f, filename, "rb") != 0 || f == NULL) {
        return -1;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fclose(f);
    return size;
}

void save_print_comparison(const char* text_file, const char* bin_file) {
    long text_size = file_size_bytes(text_file);
    long bin_size = file_size_bytes(bin_file);

    printf("\n=== СРАВНЕНИЕ ФОРМАТОВ СОХРАНЕНИЯ (Вариант 9) ===\n");
    printf("Текстовый файл (%s):  %ld байт\n", text_file, text_size);
    printf("Бинарный файл  (%s):  %ld байт\n", bin_file, bin_size);
    if (text_size >= 0 && bin_size >= 0) {
        long diff = bin_size - text_size;
        if (diff > 0) {
            printf("Разница: текстовый формат компактнее на %ld байт.\n", diff);
        } else if (diff < 0) {
            printf("Разница: бинарный формат компактнее на %ld байт.\n", -diff);
        } else {
            printf("Разница: оба файла занимают одинаковый размер.\n");
        }
    }
    printf("==================================================\n");
}
