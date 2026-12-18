#ifndef SAVE_H
#define SAVE_H

#include "player.h"

/* ЛР7: файл сохранения и заголовок формата */
#define SAVE_FILE "save.txt"
#define SAVE_HEADER "FARMER_SAVE_V1"

/* ЛР7: сохранение/загрузка профиля */
int save_game(const Player *player, int day, int hour, const char *path);
int load_game(Player **player, int *day, int *hour, const char *path);
int save_exists(const char *path);

#endif
