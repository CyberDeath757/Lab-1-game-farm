#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
#endif

/* КОНСТАНТЫ: */

/* Общие лимиты */
#define INVENTORY_SIZE 10
#define ITEM_COUNT 10
#define MAX_NAME_LEN 64
#define MAX_INPUT_LEN 256
#define MAX_ARTICLE_LEN 512

/* Имена файлов */
#define SEARCH_FILE "data/input.txt"
#define OUTPUT_FILE "data/output.txt"
#define ITEMS_FILE "data/items.txt"
#define DIARY_FILE "data/diary.txt"

/* Время */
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

/* Эффекты (вариант) */
#define EFFECT_DURATION_STEPS 10
#define EFFECT_CHANCE_PERCENT 5

/* Игрок */
#define BASE_MAX_HP 100
#define BASE_MAX_STAMINA 50
#define START_GOLD 50

/* Карта */
#define MAP_MIN_SIZE 7
#define MAP_MAX_SIZE 15
#define GOLD_BASE_MULT 10
#define FLOOR_STAMINA_COST 5
#define STEP_STAMINA_COST 1
#define MAP_TREE_CHANCE 15
#define MAP_ROCK_CHANCE 10
#define MAP_RUNE_CHANCE 8

/* Символы клеток карты */
#define WALL_CHAR '#'
#define FLOOR_CHAR '.'
#define HERO_CHAR '@'
#define STAIRS_CHAR 'U'
#define TREE_CHAR 'T'
#define ROCK_CHAR 'R'
#define RUNE_CHAR '^'

/* Общие данные */

extern char item_names[ITEM_COUNT][MAX_NAME_LEN];

/* Ввод, файлы, строки */


typedef enum {
    STATUS_HEALTHY = 0,
    STATUS_STRAIN = 1,
    STATUS_POISON = 2,
    STATUS_ENERGIZED = 3
} StatusEffect;

typedef struct {
    StatusEffect type;
    int remaining_steps;
} Buff;

/* Структура игрока и операции над ней */

typedef struct Player {
    char name[MAX_NAME_LEN];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int x, y;
    int inventory[INVENTORY_SIZE];
    Buff buff;
} Player;

typedef struct Map {
    char **grid;
    int **runes;
    int width;
    int height;
    int hero_x;
    int hero_y;
    int stairs_x;
    int stairs_y;
    int floor_number;
} Map;

#endif
