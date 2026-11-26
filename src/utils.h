#ifndef UTILS_H
#define UTILS_H

/* Общие настройки ввода, времени и файлов */
#define PERCENT_BASE 100
#define HOURS_PER_DAY 24
#define MAX_NAME_LEN 64
#define MAX_INPUT_LEN 256
#define MAX_ARTICLE_LEN 512

#define SEARCH_FILE "data/input.txt"
#define OUTPUT_FILE "data/output.txt"
#define ITEMS_FILE "data/items.txt"
#define DIARY_FILE "data/diary.txt"

#define START_HOUR 8
#define NIGHT_HOUR 2

typedef enum
{
    ITEM_EMPTY = 0,
    ITEM_WOOD = 1,
    ITEM_STONE = 2,
    ITEM_SEEDS = 3,
    ITEM_SHOVEL = 4,
    ITEM_RAKE = 5,
    ITEM_HOE = 6,
    ITEM_CART = 7,
    ITEM_WATERING_CAN = 8,
    ITEM_BASKET = 9
} ItemId;

#define ITEM_COUNT 10

void advance_time(int *day, int *hour, int hours);
int read_text(char *text, int size);
int read_number(const char *prompt, int *number);
int read_number_in_range(const char *prompt, int *number, int min, int max);
void load_items(void);
const char *item_name(int item_id);
void menu_encyclopedia(void);

#endif
