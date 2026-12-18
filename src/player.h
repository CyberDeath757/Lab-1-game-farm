#ifndef PLAYER_H
#define PLAYER_H

#include "effects.h"
#include <time.h>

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

/* ЛР7: структура статистики персонажа (вложена в Player) */
typedef struct Stats {
    int steps;              /* всего шагов в походах */
    int trees;              /* добыто деревьев */
    int rocks;              /* добыто камней */
    int heals;              /* собрано аптечек */
    int monsters;           /* побеждено монстров */
    int max_floor;          /* максимальный достигнутый этаж */
    int max_damage_dealt;   /* макс. нанесённый урон за удар */
    int max_damage_taken;   /* макс. полученный урон за удар */
    int min_floor_time;     /* рекорд скорости этажа, сек (0 = нет) */
    int total_play_seconds; /* суммарное время в игре, сек */
} Stats;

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

    /* ЛР6: базовые боевые характеристики и временные бонусы этажа */
    int attack;
    int defense;
    int floor_attack_bonus;
    int floor_defense_bonus;

    /* ЛР7: статистика персонажа (вложена) и время старта сессии */
    Stats stats;
    time_t session_start;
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

/* ЛР7: операции над статистикой */
void stats_reset(Stats *s);
void stats_print(const Stats *s);
void stats_add_step(Stats *s);
void stats_add_tree(Stats *s);
void stats_add_rock(Stats *s);
void stats_add_heal(Stats *s);
void stats_add_monster(Stats *s);
void stats_update_max_floor(Stats *s, int floor);
void stats_record_damage(Stats *s, int dealt, int taken);
void stats_record_floor_time(Stats *s, double seconds);
void stats_add_play_time(Stats *s, double seconds);

#endif
