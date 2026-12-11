#include "entity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===== НАЧАЛО КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */

/* Увеличивает характеристики объекта в зависимости от номера этажа */
static int entity_scale_value(int value, int floor_number)
{
    int percent = ENTITY_PERCENT_BASE + (floor_number - 1) * ENTITY_FLOOR_GROWTH_PERCENT;
    return value * percent / ENTITY_PERCENT_BASE;
}

/* Находит свободную клетку для размещения нового объекта */
static int entity_find_free_cell(const Map *map, int *x, int *y)
{
    for (int attempt = 0; attempt < ENTITY_FREE_CELL_ATTEMPTS; attempt++)
    {
        int px = 1 + rand() % (map->width - 2);
        int py = 1 + rand() % (map->height - 2);
        if (map->grid[py][px] == FLOOR_CHAR && !map->runes[py][px])
        {
            *x = px;
            *y = py;
            return 1;
        }
    }

    for (int py = 1; py < map->height - 1; py++)
    {
        for (int px = 1; px < map->width - 1; px++)
        {
            if (map->grid[py][px] == FLOOR_CHAR && !map->runes[py][px])
            {
                *x = px;
                *y = py;
                return 1;
            }
        }
    }
    return 0;
}

/* Записывает характеристики объекта в следующий элемент массива */
static void entity_set(Entity *entity, EntityType type, char symbol,
    int x, int y, int hp, int attack, int defense, int drop_item_id)
{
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
}

/* Создаёт динамический массив ресурсов и дополнительных объектов этажа */
int entity_generate(Map *map, int floor_number, Entity **entities, int *count)
{
    if (!map || !entities || !count) return 0;

    *entities = NULL;
    *count = 0;

    int resource_count = 0;
    for (int y = 1; y < map->height - 1; y++)
    {
        for (int x = 1; x < map->width - 1; x++)
        {
            if (map->grid[y][x] == TREE_CHAR || map->grid[y][x] == ROCK_CHAR)
                resource_count++;
        }
    }

    int capacity = resource_count + ENTITY_SPECIAL_COUNT;
    Entity *array = (Entity *)calloc((size_t)capacity, sizeof(Entity));
    if (!array)
    {
        printf("Ошибка: не удалось выделить память под сущности этажа.\n");
        return 0;
    }

    for (int y = 1; y < map->height - 1; y++)
    {
        for (int x = 1; x < map->width - 1; x++)
        {
            if (map->grid[y][x] == TREE_CHAR)
            {
                entity_set(&array[*count], ENT_TREE, ENTITY_TREE_CHAR, x, y,
                    entity_scale_value(ENTITY_TREE_HP, floor_number), 0, 0, 1);
                (*count)++;
            }
            else if (map->grid[y][x] == ROCK_CHAR)
            {
                entity_set(&array[*count], ENT_ROCK, ENTITY_ROCK_CHAR, x, y,
                    entity_scale_value(ENTITY_ROCK_HP, floor_number), 0, 0, 2);
                (*count)++;
            }
        }
    }

    const EntityType types[ENTITY_SPECIAL_COUNT] = {
        ENT_HEAL, ENT_MONSTER, ENT_FOUNTAIN, ENT_BLOOD
    };
    const char symbols[ENTITY_SPECIAL_COUNT] = {
        ENTITY_HEAL_CHAR, ENTITY_MONSTER_CHAR,
        ENTITY_FOUNTAIN_CHAR, ENTITY_BLOOD_CHAR
    };

    for (int i = 0; i < ENTITY_SPECIAL_COUNT; i++)
    {
        int x, y;
        if (!entity_find_free_cell(map, &x, &y)) continue;

        int hp = 0, attack = 0, defense = 0, drop = 0;
        if (types[i] == ENT_HEAL) hp = ENTITY_HEAL_HP;
        if (types[i] == ENT_MONSTER)
        {
            hp = entity_scale_value(ENTITY_MONSTER_HP, floor_number);
            attack = entity_scale_value(ENTITY_MONSTER_ATTACK, floor_number);
            defense = entity_scale_value(ENTITY_MONSTER_DEFENSE, floor_number);
        }
        entity_set(&array[*count], types[i], symbols[i], x, y,
            hp, attack, defense, drop);
        map->grid[y][x] = symbols[i];
        (*count)++;
    }

    *entities = array;
    printf("Создано сущностей на этаже: %d\n", *count);
    return 1;
}

/* Освобождает массив сущностей при выходе или смене этажа */
void entity_destroy(Entity **entities, int *count)
{
    if (!entities || !*entities) return;
    printf("Память массива сущностей по адресу %p освобождена\n",
        (void *)*entities);
    free(*entities);
    *entities = NULL;
    if (count) *count = 0;
}

/* Ищет живую сущность по координатам клетки */
int entity_find(const Entity *entities, int count, int x, int y)
{
    if (!entities) return -1;
    for (int i = 0; i < count; i++)
    {
        if (entities[i].is_alive && entities[i].x == x && entities[i].y == y)
            return i;
    }
    return -1;
}

/* Добавляет предмет в первый свободный слот инвентаря */
static int entity_add_item(Player *player, int item_id)
{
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

/* Перемещает героя на клетку использованного объекта */
static void entity_move_hero(Map *map, const Entity *entity)
{
    if (map->hero_x == map->stairs_down_x &&
        map->hero_y == map->stairs_down_y)
        map->grid[map->hero_y][map->hero_x] = STAIRS_DOWN_CHAR;
    else if (map->grid[map->hero_y][map->hero_x] == HERO_CHAR)
        map->grid[map->hero_y][map->hero_x] = FLOOR_CHAR;
    map->hero_x = entity->x;
    map->hero_y = entity->y;
    map->grid[entity->y][entity->x] = HERO_CHAR;
}

/* Рассчитывает урон с учётом защиты цели */
static int entity_calculate_damage(int attack, int defense)
{
    int damage = attack - defense / 2;
    return damage < ENTITY_MIN_DAMAGE ? ENTITY_MIN_DAMAGE : damage;
}

/* Обрабатывает добычу, лечение, бой и объекты варианта № 2 */
int entity_interact(Player *player, Map *map, Entity *entity,
    int floor_number, char *event, int event_size,
    int *resources_collected, int *monsters_defeated)
{
    if (!player || !map || !entity || !entity->is_alive) return 0;

    switch (entity->type)
    {
    case ENT_TREE:
    case ENT_ROCK:
    {
        entity->hp -= player->attack;
        if (entity->hp <= 0)
        {
            entity->is_alive = 0;
            map->grid[entity->y][entity->x] = FLOOR_CHAR;
            if (entity_add_item(player, entity->drop_item_id))
                snprintf(event, (size_t)event_size,
                    "Объект разрушен: получено %s",
                    player_item_name(entity->drop_item_id));
            else
                snprintf(event, (size_t)event_size,
                    "Объект разрушен, но рюкзак полон — предмет потерян");
            if (resources_collected) (*resources_collected)++;
        }
        else
        {
            snprintf(event, (size_t)event_size,
                "Нанесено %d урона объекту, прочность: %d/%d",
                player->attack, entity->hp, entity->max_hp);
        }
        return 1;
    }

    case ENT_HEAL:
        player->hp += ENTITY_HEAL_HP;
        if (player->hp > player->max_hp) player->hp = player->max_hp;
        player->stamina += ENTITY_HEAL_STAMINA;
        if (player->stamina > player->max_stamina)
            player->stamina = player->max_stamina;
        entity_move_hero(map, entity);
        entity->is_alive = 0;
        snprintf(event, (size_t)event_size,
            "Собраны целебные ягоды: восстановлены HP и выносливость");
        return 1;

    case ENT_MONSTER:
    {
        int damage = entity_calculate_damage(player->attack, entity->defense);
        entity->hp -= damage;
        if (entity->hp <= 0)
        {
            entity->is_alive = 0;
            map->grid[entity->y][entity->x] = FLOOR_CHAR;
            player_add_gold(player, ENTITY_MONSTER_GOLD * floor_number);
            if (rand() % ENTITY_PERCENT_BASE < ENTITY_TROPHY_CHANCE)
            {
                if (entity_add_item(player, ENTITY_TROPHY_ITEM_ID))
                    snprintf(event, (size_t)event_size,
                        "Монстр побеждён: +%d золота, трофей %s",
                        ENTITY_MONSTER_GOLD * floor_number, player_item_name(9));
                else
                    snprintf(event, (size_t)event_size,
                        "Монстр побеждён: +%d золота, рюкзак полон",
                        ENTITY_MONSTER_GOLD * floor_number);
            }
            else
                snprintf(event, (size_t)event_size,
                    "Монстр побеждён: +%d золота",
                    ENTITY_MONSTER_GOLD * floor_number);
            if (monsters_defeated) (*monsters_defeated)++;
            return 1;
        }

        int received = entity_calculate_damage(entity->attack, player->defense);
        player_take_damage(player, received);
        snprintf(event, (size_t)event_size,
            "Вы нанесли %d урона. Монстр ответил: -%d HP",
            damage, received);
        return player->hp > 0;
    }

    case ENT_FOUNTAIN:
    {
        int effect = rand() % ENTITY_FOUNTAIN_EFFECT_COUNT;
        if (effect == 0)
        {
            player->attack += ENTITY_FOUNTAIN_CHANGE;
            snprintf(event, (size_t)event_size, "Фонтан усилил атаку на %d",
                ENTITY_FOUNTAIN_CHANGE);
        }
        else if (effect == 1)
        {
            player->defense += ENTITY_FOUNTAIN_CHANGE;
            snprintf(event, (size_t)event_size, "Фонтан усилил защиту на %d",
                ENTITY_FOUNTAIN_CHANGE);
        }
        else if (effect == 2)
        {
            player->attack -= ENTITY_FOUNTAIN_CHANGE;
            if (player->attack < ENTITY_MIN_ATTACK) player->attack = ENTITY_MIN_ATTACK;
            snprintf(event, (size_t)event_size, "Фонтан ослабил атаку на %d",
                ENTITY_FOUNTAIN_CHANGE);
        }
        else
        {
            player->defense -= ENTITY_FOUNTAIN_CHANGE;
            if (player->defense < ENTITY_MIN_DEFENSE) player->defense = ENTITY_MIN_DEFENSE;
            snprintf(event, (size_t)event_size, "Фонтан ослабил защиту на %d",
                ENTITY_FOUNTAIN_CHANGE);
        }
        entity_move_hero(map, entity);
        entity->is_alive = 0;
        return 1;
    }

    case ENT_BLOOD:
        player->hp = (player->hp + 1) / 2;
        player->max_hp += player->max_hp * ENTITY_BLOOD_HP_PERCENT / 100;
        if (player->max_hp < ENTITY_MIN_HP) player->max_hp = ENTITY_MIN_HP;
        if (player->hp > player->max_hp) player->hp = player->max_hp;
        entity_move_hero(map, entity);
        entity->is_alive = 0;
        snprintf(event, (size_t)event_size,
            "Кристалл крови: HP уменьшено вдвое, max HP увеличено на 10%%");
        return 1;
    }
    return 0;
}

/* Возвращает боевые характеристики к исходным значениям нового этажа */
void entity_reset_floor_effects(Player *player)
{
    if (!player) return;
    player->attack = BASE_ATTACK;
    player->defense = BASE_DEFENSE;
}
/* ===== КОНЕЦ КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */
