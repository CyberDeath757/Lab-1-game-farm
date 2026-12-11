#ifndef PLAYER_H
#define PLAYER_H

#include "effects.h"

/* Общие лимиты */
/* Общие лимиты игрока и инвентаря */
#define INVENTORY_SIZE 10
#define ITEM_COUNT 10
#define MAX_NAME_LEN 64

/* Игрок */
#define BASE_MAX_HP 100
#define BASE_MAX_STAMINA 50
#define START_GOLD 50

/* ЛР6: начальные боевые характеристики */
#define BASE_ATTACK 5
#define BASE_DEFENSE 2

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

    /* Начало изменений ЛР6 */
    /* ЛР6: базовые боевые характеристики и временные бонусы этажа */
    int attack;
    int defense;
    int floor_attack_bonus;
    int floor_defense_bonus;
    /* Конец изменений ЛР6 */
} Player;

void player_destroy(Player *player);
int player_exists(const Player *player);
Player *player_create(void);
void player_restore_full(Player *player);
void player_add_gold(Player *player, int amount);
void player_take_gold_percent(Player *player, int percent);
void player_take_damage(Player *player, int dmg);
int player_spend_stamina(Player *player, int amount);

const char *player_item_name(int item_id);
void player_set_item_name(int item_id, const char *name);
int player_find_item_id(const char *name);

#endif
