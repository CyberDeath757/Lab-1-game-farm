#ifndef GAME_H
#define GAME_H

#include "player.h"
#include "map.h"

#define GOLD_BASE_MULT 10
#define FLOOR_STAMINA_COST 5
#define STEP_STAMINA_COST 1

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

void menu_time(int *day, int *hour, Player *player);
void menu_adventure(Player *player, int *day, int *hour);

#endif
