#ifndef PLAYER_H
#define PLAYER_H
#include "common.h"

/* Структура игрока и операции над ней */
void player_destroy(Player *player);
int player_exists(const Player *player);
Player *player_create(void);
void player_restore_full(Player *player);
void player_add_gold(Player *player, int amount);
void player_take_gold_percent(Player *player, int percent);
void player_take_damage(Player *player, int dmg);
int player_spend_stamina(Player *player, int amount);

#endif
