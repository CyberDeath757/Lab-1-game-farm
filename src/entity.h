#ifndef ENTITY_H
#define ENTITY_H

#include <stddef.h>
#include "map.h"
#include "player.h"

/* Начало модуля ЛР6 */

/* ЛР6: параметры генерации и взаимодействия с сущностями */
#define ENTITY_FLOOR_MULTIPLIER 0.20f
#define ENTITY_ACTION_STAMINA 2
#define ENTITY_HEAL_HP 30
#define ENTITY_HEAL_STAMINA 20
#define ENTITY_TROPHY_CHANCE 25
#define ENTITY_MONSTER_GOLD_BASE 10

#define ENTITY_TREE_BASE_HP 15
#define ENTITY_ROCK_BASE_HP 20
#define ENTITY_MONSTER_BASE_HP 30
#define ENTITY_MONSTER_BASE_ATTACK 6
#define ENTITY_MONSTER_BASE_DEFENSE 2

typedef enum EntityType {
    ENT_TREE,
    ENT_ROCK,
    ENT_HEAL,
    ENT_MONSTER,
    ENT_FOUNTAIN,
    ENT_BLOOD_CRYSTAL
} EntityType;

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

typedef enum EntityResult {
    ENTITY_RESULT_NONE,
    ENTITY_RESULT_USED,
    ENTITY_RESULT_RESOURCE_COLLECTED,
    ENTITY_RESULT_MONSTER_KILLED,
    ENTITY_RESULT_HEAL,
    ENTITY_RESULT_EVACUATED
} EntityResult;

/* Создаёт динамический массив объектов текущего этажа */
Entity *entity_generate(Map *map, int floor_number, int *count);

/* Освобождает память массива сущностей */
void entity_destroy(Entity **entities, int *count);

/* Ищет живую сущность по координатам */
Entity *entity_find(Entity *entities, int count, int x, int y);

/* Выполняет взаимодействие игрока с выбранной сущностью */
EntityResult entity_interact(Entity *entity, Player *player, Map *map,
    int floor_number, char *message, size_t message_size);

/* Сбрасывает временные бонусы при переходе на новый этаж */
void entity_reset_floor_bonuses(Player *player);

/* Записывает краткий отчёт о завершённом походе */
void entity_write_trip_diary(int day, int floor_number,
    int resources_collected, int monsters_defeated);

/* Конец модуля ЛР6 */

#endif
