#ifndef GAME_H
#define GAME_H
#include "common.h"

/* Время и режим дня */
void advance_time(int *day, int *hour, int hours);
int hours_until_night(int hour);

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
void write_diary(const Player *player, int day, int hour);
void menu_diary(const Player *player, int day, int hour);
int contains_word_ci(const char *line, const char *word);
void wrap_word_in_brackets(const char *src, const char *word, char *dest, int dest_size);
void process_encyclopedia(const char *search_word);
void menu_encyclopedia(void);
void map_render(const Map *map, const Player *player, int day, int hour);
int ask_direction(int *dx, int *dy);
int run_adventure(Player *player, int *day, int *hour);
void menu_adventure(Player *player, int *day, int *hour);
void print_main_menu(void);

#endif
