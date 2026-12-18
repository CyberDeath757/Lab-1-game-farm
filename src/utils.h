#ifndef UTILS_H
#define UTILS_H

/* КОНСТАНТЫ: */
#include "player.h"
#include "map.h"

/* Общие лимиты ввода и файлов */
#define MAX_INPUT_LEN 256
#define MAX_ARTICLE_LEN 512

/* Имена файлов */
#define SEARCH_FILE "data/input.txt"
#define OUTPUT_FILE "data/output.txt"
#define ITEMS_FILE "data/items.txt"
#define DIARY_FILE "data/diary.txt"

/* Время и режим дня */
#define START_HOUR 8
#define NIGHT_HOUR 2

/* Коды пунктов главного меню */
#define MENU_EXIT 0
#define MENU_CREATE 1
#define MENU_CARD 2
#define MENU_TIME 3
#define MENU_INVENTORY 4
#define MENU_PUT_ITEM 5
#define MENU_DROP_SLOT 6
#define MENU_FAVORITE 7
#define MENU_FIND_ITEM 8
#define MENU_DIARY 9
#define MENU_ENCYCLOPEDIA 10
#define MENU_DROP_ID 11
#define MENU_ADVENTURE 12
#ifndef UTILS_H
#define UTILS_H

/* КОНСТАНТЫ: */
#include "player.h"
#include "map.h"

/* Общие лимиты ввода и файлов */
#define MAX_INPUT_LEN 256
#define MAX_ARTICLE_LEN 512

/* Имена файлов */
#define SEARCH_FILE "data/input.txt"
#define OUTPUT_FILE "data/output.txt"
#define ITEMS_FILE "data/items.txt"
#define DIARY_FILE "data/diary.txt"

/* Время и режим дня */
#define START_HOUR 8
#define NIGHT_HOUR 2

/* Коды пунктов главного меню */
#define MENU_EXIT 0
#define MENU_CREATE 1
#define MENU_CARD 2
#define MENU_TIME 3
#define MENU_INVENTORY 4
#define MENU_PUT_ITEM 5
#define MENU_DROP_SLOT 6
#define MENU_FAVORITE 7
#define MENU_FIND_ITEM 8
#define MENU_DIARY 9
#define MENU_ENCYCLOPEDIA 10
#define MENU_DROP_ID 11
#define MENU_ADVENTURE 12
/* ЛР7: новые пункты меню */
#define MENU_SAVE 13
#define MENU_LOAD 14
#define MENU_STATS 15

/* Ввод, файлы, строки */
int read_text(char *text, int size);
int read_number(const char *prompt, int *number);
int read_number_in_range(const char *prompt, int *number, int min, int max);
/* ЛР7: чтение пункта меню с поддержкой клавиш S/L/P */
int read_menu_choice(const char *prompt, int *choice);
void load_items(void);

/* Главное меню и подменю */
void player_print_card(const Player *player, int day, int hour);
void menu_create(Player **player);
void menu_time(int *day, int *hour, Player *player);
void menu_inventory(const Player *player);
void menu_put_item(Player *player);
void menu_drop_slot(Player *player);
void menu_favorite(const Player *player);
void menu_find_item(const Player *player);
void menu_drop_id(Player *player);
void menu_diary(const Player *player, int day, int hour);
void menu_encyclopedia(void);
void menu_adventure(Player *player, int *day, int *hour);

/* ЛР7: сохранение, загрузка и статистика */
void menu_save(Player *player, int day, int hour);
void menu_load(Player **player, int *day, int *hour);
void menu_stats(const Player *player);

#endif/* ЛР7: новые пункты меню */
#define MENU_SAVE 13
#define MENU_LOAD 14
#define MENU_STATS 15

/* Ввод, файлы, строки */
int read_text(char *text, int size);
int read_number(const char *prompt, int *number);
int read_number_in_range(const char *prompt, int *number, int min, int max);
/* ЛР7: чтение пункта меню с поддержкой клавиш S/L/P */
int read_menu_choice(const char *prompt, int *choice);
void load_items(void);

/* Главное меню и подменю */
void player_print_card(const Player *player, int day, int hour);
void menu_create(Player **player);
void menu_time(int *day, int *hour, Player *player);
void menu_inventory(const Player *player);
void menu_put_item(Player *player);
void menu_drop_slot(Player *player);
void menu_favorite(const Player *player);
void menu_find_item(const Player *player);
void menu_drop_id(Player *player);
void menu_diary(const Player *player, int day, int hour);
void menu_encyclopedia(void);
void menu_adventure(Player *player, int *day, int *hour);

/* ЛР7: сохранение, загрузка и статистика */
void menu_save(Player *player, int day, int hour);
void menu_load(Player **player, int *day, int *hour);
void menu_stats(const Player *player);

#endif
