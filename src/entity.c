#include "entity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Начало модуля ЛР6 */

/* Увеличивает характеристики объектов в зависимости от номера этажа */
static int entity_scale_value(int value, int floor_number)
{
    float multiplier = 1.0f +
        (float)(floor_number - 1) * ENTITY_FLOOR_MULTIPLIER;
    int result = (int)(value * multiplier + 0.5f);
    return result > 0 ? result : 1;
}

/* Добавляет сущность в выделенный массив */
static int entity_add(Entity *entities, int capacity, int *count,
    EntityType type, char symbol, int x, int y, int hp,
    int attack, int defense, int drop_item_id)
{
    if (!entities || !count || *count >= capacity) return 0;

    Entity *entity = &entities[*count];
    entity->type = type;
    entity->symbol = symbol;
    entity->x = x;
    entity->y = y;
    entity->hp = hp;
    entity->max_hp = hp;
    entity->attack = attack;
    entity->defense = defense;
    entity->drop_item_id = drop_item_id;
    entity->is_alive = 1;
    (*count)++;
    return 1;
}

/* Проверяет, занята ли клетка другой живой сущностью */
static int entity_cell_is_used(Entity *entities, int count, int x, int y)
{
    return entity_find(entities, count, x, y) != NULL;
}

/* Находит свободную клетку для дополнительного объекта */
static int entity_find_free_cell(Map *map, Entity *entities, int count,
    int *x, int *y)
{
    if (!map || !x || !y) return 0;

    for (int attempt = 0; attempt < map->width * map->height * 3; attempt++)
    {
        int tx = 1 + rand() % (map->width - 2);
        int ty = 1 + rand() % (map->height - 2);

        if (map->grid[ty][tx] == FLOOR_CHAR &&
            !map->runes[ty][tx] &&
            !entity_cell_is_used(entities, count, tx, ty))
        {
            *x = tx;
            *y = ty;
            return 1;
        }
    }

    for (int ty = 1; ty < map->height - 1; ty++)
    {
        for (int tx = 1; tx < map->width - 1; tx++)
        {
            if (map->grid[ty][tx] == FLOOR_CHAR &&
                !map->runes[ty][tx] &&
                !entity_cell_is_used(entities, count, tx, ty))
            {
                *x = tx;
                *y = ty;
                return 1;
            }
        }
    }
    return 0;
}

/* Создаёт массив ресурсов, монстров и особых объектов этажа */
Entity *entity_generate(Map *map, int floor_number, int *count)
{
    if (!map || !count || map->width <= 2 || map->height <= 2) return NULL;

    int capacity = map->width * map->height;
    Entity *entities = (Entity *)calloc((size_t)capacity, sizeof(Entity));
    if (!entities)
    {
        printf("Ошибка: не удалось выделить память под сущности этажа.\n");
        *count = 0;
        return NULL;
    }

    *count = 0;

    for (int y = 1; y < map->height - 1; y++)
    {
        for (int x = 1; x < map->width - 1; x++)
        {
            if (map->grid[y][x] == TREE_CHAR)
            {
                entity_add(entities, capacity, count, ENT_TREE, TREE_CHAR,
                    x, y, entity_scale_value(ENTITY_TREE_BASE_HP, floor_number),
                    0, 0, 1);
            }
            else if (map->grid[y][x] == ROCK_CHAR)
            {
                entity_add(entities, capacity, count, ENT_ROCK, ROCK_CHAR,
                    x, y, entity_scale_value(ENTITY_ROCK_BASE_HP, floor_number),
                    0, 0, 2);
            }
        }
    }

    int x, y;

    if (entity_find_free_cell(map, entities, *count, &x, &y))
        entity_add(entities, capacity, count, ENT_HEAL, '+', x, y,
            1, 0, 0, 0);

    if (entity_find_free_cell(map, entities, *count, &x, &y))
        entity_add(entities, capacity, count, ENT_MONSTER, 'M', x, y,
            entity_scale_value(ENTITY_MONSTER_BASE_HP, floor_number),
            entity_scale_value(ENTITY_MONSTER_BASE_ATTACK, floor_number),
            entity_scale_value(ENTITY_MONSTER_BASE_DEFENSE, floor_number), 0);

    /* Вариант 2: на каждом этаже размещаются фонтан и кристалл крови */
    if (entity_find_free_cell(map, entities, *count, &x, &y))
        entity_add(entities, capacity, count, ENT_FOUNTAIN, 'F', x, y,
            1, 0, 0, 0);

    if (entity_find_free_cell(map, entities, *count, &x, &y))
        entity_add(entities, capacity, count, ENT_BLOOD_CRYSTAL, '*', x, y,
            1, 0, 0, 0);

    return entities;
}

/* Освобождает память массива сущностей */
void entity_destroy(Entity **entities, int *count)
{
    if (!entities || !*entities) return;
    printf("Память массива сущностей по адресу %p освобождена\n",
        (void *)*entities);
    free(*entities);
    *entities = NULL;
    if (count) *count = 0;
}

/* Ищет живую сущность по координатам */
Entity *entity_find(Entity *entities, int count, int x, int y)
{
    if (!entities) return NULL;
    for (int i = 0; i < count; i++)
    {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y)
            return &entities[i];
    }
    return NULL;
}

/* Находит первый свободный слот и добавляет предмет в инвентарь */
static int entity_add_item(Player *player, int item_id)
{
    if (!player || item_id <= 0 || item_id >= ITEM_COUNT) return 0;

    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        if (player->inventory[i] == 0)
        {
            player->inventory[i] = item_id;
            return 1;
        }
    }
    return 0;
}

/* Рассчитывает урон с учётом защиты цели */
static int entity_calculate_damage(int attack, int defense)
{
    int damage = attack - defense / 2;
    return damage < 1 ? 1 : damage;
}

/* Перемещает героя на клетку собранной аптечки */
static void entity_move_player_to(Map *map, Player *player, int x, int y)
{
    if (map->hero_x == map->stairs_down_x &&
        map->hero_y == map->stairs_down_y)
        map->grid[map->hero_y][map->hero_x] = STAIRS_DOWN_CHAR;
    else
        map->grid[map->hero_y][map->hero_x] = FLOOR_CHAR;

    map->hero_x = x;
    map->hero_y = y;
    map->grid[y][x] = HERO_CHAR;
    player->x = x;
    player->y = y;
}

/* Выполняет пошаговый бой с монстром */
/* ЛР7: считаем max_dealt/max_taken и передаём в stats_record_damage */
static EntityResult entity_fight(Entity *entity, Player *player, int floor_number,
    char *message, size_t message_size)
{
    int player_attack = player->attack + player->floor_attack_bonus;
    int player_defense = player->defense + player->floor_defense_bonus;
    int total_player_damage = 0;
    int total_monster_damage = 0;
    int max_dealt = 0;
    int max_taken = 0;

    while (entity->hp > 0 && player->hp > 0)
    {
        int damage = entity_calculate_damage(player_attack, entity->defense);
        entity->hp -= damage;
        total_player_damage += damage;
        if (damage > max_dealt) max_dealt = damage;

        if (entity->hp <= 0) break;

        damage = entity_calculate_damage(entity->attack, player_defense);
        player_take_damage(player, damage);
        total_monster_damage += damage;
        if (damage > max_taken) max_taken = damage;
    }

    /* ЛР7: фиксируем максимальный урон за удар в статистике */
    stats_record_damage(&player->stats, max_dealt, max_taken);

    if (player->hp <= 0)
    {
        snprintf(message, message_size,
            "Монстр нанёс %d урона. Вы потеряли сознание",
            total_monster_damage);
        return ENTITY_RESULT_EVACUATED;
    }

    entity->is_alive = 0;
    int reward = ENTITY_MONSTER_GOLD_BASE * floor_number;
    player_add_gold(player, reward);

    int trophy_item_id = 0;
    if (rand() % 100 < ENTITY_TROPHY_CHANCE)
    {
        int item_id = (rand() % 2) + 1;
        if (entity_add_item(player, item_id))
            trophy_item_id = item_id;
    }

    if (trophy_item_id != 0)
    {
        snprintf(message, message_size,
            "Монстр побеждён: нанесено %d урона, получено %d золота и трофей %s",
            total_player_damage, reward, player_item_name(trophy_item_id));
    }
    else
    {
        snprintf(message, message_size,
            "Монстр побеждён: нанесено %d урона, получено %d золота",
            total_player_damage, reward);
    }
    return ENTITY_RESULT_MONSTER_KILLED;
}

/* Выполняет взаимодействие игрока с выбранной сущностью */
EntityResult entity_interact(Entity *entity, Player *player, Map *map,
    int floor_number, char *message, size_t message_size)
{
    if (!entity || !entity->is_alive || !player || !map ||
        !message || message_size == 0)
        return ENTITY_RESULT_NONE;

    message[0] = '\0';

    switch (entity->type)
    {
    case ENT_TREE:
    case ENT_ROCK:
    {
        int attack = player->attack + player->floor_attack_bonus;
        if (attack < 1) attack = 1;
        entity->hp -= attack;

        if (entity->hp <= 0)
        {
            entity->is_alive = 0;
            map->grid[entity->y][entity->x] = FLOOR_CHAR;

            if (entity_add_item(player, entity->drop_item_id))
            {
                snprintf(message, message_size,
                    "Ресурс уничтожен: получено %s",
                    player_item_name(entity->drop_item_id));
                return ENTITY_RESULT_RESOURCE_COLLECTED;
            }

            snprintf(message, message_size,
                "Ресурс уничтожен. Рюкзак полон!");
            return ENTITY_RESULT_USED;
        }

        snprintf(message, message_size,
            "Нанесено %d урона ресурсу. Осталось прочности: %d",
            attack, entity->hp);
        return ENTITY_RESULT_USED;
    }

    case ENT_HEAL:
    {
        entity->is_alive = 0;
        entity_move_player_to(map, player, entity->x, entity->y);

        player->hp += ENTITY_HEAL_HP;
        if (player->hp > player->max_hp) player->hp = player->max_hp;
        player->stamina += ENTITY_HEAL_STAMINA;
        if (player->stamina > player->max_stamina)
            player->stamina = player->max_stamina;

        snprintf(message, message_size,
            "Собрана аптечка: восстановлено до %d HP и %d выносливости",
            ENTITY_HEAL_HP, ENTITY_HEAL_STAMINA);
        return ENTITY_RESULT_HEAL;
    }

    case ENT_MONSTER:
        return entity_fight(entity, player, floor_number, message, message_size);

    case ENT_FOUNTAIN:
    {
        int effect = rand() % 4;
        entity->is_alive = 0;

        switch (effect)
        {
        case 0:
            player->floor_attack_bonus++;
            snprintf(message, message_size, "Фонтан усилил атаку на 1 до конца этажа");
            break;
        case 1:
            player->floor_defense_bonus++;
            snprintf(message, message_size, "Фонтан усилил защиту на 1 до конца этажа");
            break;
        case 2:
            player->floor_attack_bonus--;
            snprintf(message, message_size, "Фонтан ослабил атаку на 1 до конца этажа");
            break;
        default:
            player->floor_defense_bonus--;
            snprintf(message, message_size, "Фонтан ослабил защиту на 1 до конца этажа");
            break;
        }
        return ENTITY_RESULT_USED;
    }

    case ENT_BLOOD_CRYSTAL:
    {
        entity->is_alive = 0;
        int damage = player->hp / 2;
        player_take_damage(player, damage);

        int increase = (player->max_hp + 9) / 10;
        if (increase < 1) increase = 1;
        player->max_hp += increase;

        snprintf(message, message_size,
            "Кристалл крови отнял %d HP. Максимальное здоровье увеличено до %d",
            damage, player->max_hp);
        return ENTITY_RESULT_USED;
    }

    default:
        return ENTITY_RESULT_NONE;
    }
}

/* Сбрасывает временные бонусы при переходе на новый этаж */
void entity_reset_floor_bonuses(Player *player)
{
    if (!player) return;
    player->floor_attack_bonus = 0;
    player->floor_defense_bonus = 0;
}

/* Записывает краткий отчёт о завершённом походе */
void entity_write_trip_diary(int day, int floor_number,
    int resources_collected, int monsters_defeated)
{
    FILE *file = fopen("data/diary.txt", "a");
    if (!file)
    {
        printf("Ошибка: не удалось записать отчёт в data/diary.txt\n");
        return;
    }

    fprintf(file, "===== Отчёт о походе =====\n");
    fprintf(file, "День: %d\n", day);
    fprintf(file, "Этаж: %d\n", floor_number);
    fprintf(file, "Добыто ресурсов: %d\n", resources_collected);
    fprintf(file, "Побеждено монстров: %d\n\n", monsters_defeated);
    fclose(file);
}

/* Конец модуля ЛР6 */
