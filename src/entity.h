#ifndef ENTITY_H
#define ENTITY_H

#include "map.h"
#include "player.h"

/* ===== НАЧАЛО КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */

#define ENTITY_TREE_CHAR 'T'
#define ENTITY_ROCK_CHAR 'R'
#define ENTITY_HEAL_CHAR '+'
#define ENTITY_MONSTER_CHAR 'M'
#define ENTITY_FOUNTAIN_CHAR 'F'
#define ENTITY_BLOOD_CHAR '*'

#define ENTITY_TREE_HP 10
#define ENTITY_ROCK_HP 15
#define ENTITY_HEAL_HP 25
#define ENTITY_HEAL_STAMINA 15
#define ENTITY_MONSTER_HP 12
#define ENTITY_MONSTER_ATTACK 5
#define ENTITY_MONSTER_DEFENSE 2
#define ENTITY_FLOOR_GROWTH_PERCENT 20
#define ENTITY_FOUNTAIN_CHANGE 2
#define ENTITY_TROPHY_CHANCE 25
#define ENTITY_MONSTER_GOLD 10
#define ENTITY_BLOOD_HP_PERCENT 10
#define ENTITY_SPECIAL_COUNT 4
#define ENTITY_PERCENT_BASE 100
#define ENTITY_FREE_CELL_ATTEMPTS 500
#define ENTITY_FOUNTAIN_EFFECT_COUNT 4
#define ENTITY_MIN_ATTACK 1
#define ENTITY_MIN_DEFENSE 0
#define ENTITY_MIN_HP 1
#define ENTITY_MIN_DAMAGE 1
#define ENTITY_TROPHY_ITEM_ID 9

/* Типы объектов, которые размещаются на этаже */
typedef enum EntityType {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_FOUNTAIN,
    ENT_BLOOD
} EntityType;

/* Характеристики и состояние отдельного объекта игрового мира */
typedef struct Entity {
    EntityType type;
    char symbol;
    int x;
    int y;
    int hp;
    int max_hp;
    int attack;
    int defense;
    int drop_item_id;
    int is_alive;
} Entity;

int entity_generate(Map *map, int floor_number, Entity **entities, int *count);
void entity_destroy(Entity **entities, int *count);
int entity_find(const Entity *entities, int count, int x, int y);
int entity_interact(Player *player, Map *map, Entity *entity,
    int floor_number, char *event, int event_size,
    int *resources_collected, int *monsters_defeated);
void entity_reset_floor_effects(Player *player);

/* ===== КОНЕЦ КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */

#endif
