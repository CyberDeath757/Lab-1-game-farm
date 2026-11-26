#ifndef PLAYER_H
#define PLAYER_H

#include "utils.h"

#define INVENTORY_SIZE 10
#define EFFECT_DURATION_STEPS 10
#define EFFECT_CHANCE_PERCENT 5
#define POISON_DAMAGE 2
#define BASE_MAX_HP 100
#define BASE_MAX_STAMINA 50
#define START_GOLD 50

typedef enum
{
    STATUS_HEALTHY = 0,
    STATUS_STRAIN = 1,
    STATUS_POISON = 2,
    STATUS_ENERGIZED = 3
} StatusEffect;

typedef struct
{
    StatusEffect type;
    int remaining_steps;
} Buff;

typedef struct Player
{
    char name[MAX_NAME_LEN];
    int hp;
    int max_hp;
    int stamina;
    int max_stamina;
    int gold;
    int x;
    int y;
    int inventory[INVENTORY_SIZE];
    Buff buff;
} Player;

void buff_clear(Buff *buff);
int buff_is_active(const Buff *buff);
const char *buff_name(StatusEffect type);
void buff_print(const Buff *buff);
int buff_try_random(Buff *buff);
int buff_doubles_stamina_cost(const Buff *buff);
int buff_makes_step_free(const Buff *buff);
int buff_damage_per_step(const Buff *buff);
void buff_tick(Buff *buff);

void player_destroy(Player *player);
int player_exists(const Player *player);
Player *player_create(void);
void player_restore_full(Player *player);
void player_add_gold(Player *player, int amount);
void player_take_gold_percent(Player *player, int percent);
void player_take_damage(Player *player, int dmg);
int player_spend_stamina(Player *player, int amount);
void player_print_card(const Player *player, int day, int hour);

void menu_create(Player **player);
void menu_inventory(const Player *player);
void menu_put_item(Player *player);
void menu_drop_slot(Player *player);
void menu_favorite(const Player *player);
void menu_find_item(const Player *player);
void menu_drop_id(Player *player);
void menu_diary(const Player *player, int day, int hour);

#endif
