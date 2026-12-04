#include "map.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int map_alloc(Map *map, int height, int width)
{
    map->height = height;
    map->width = width;

    map->grid = (char **)malloc(height * sizeof(char *));
    map->runes = (int **)malloc(height * sizeof(int *));
    if (!map->grid || !map->runes)
    {
        free(map->grid);
        free(map->runes);
        map->grid = NULL;
        map->runes = NULL;
        return 0;
    }

    for (int y = 0; y < height; y++)
    {
        map->grid[y] = NULL;
        map->runes[y] = NULL;
    }

    for (int y = 0; y < height; y++)
    {
        map->grid[y] = (char *)malloc(width * sizeof(char));
        map->runes[y] = (int *)calloc(width, sizeof(int));
        if (!map->grid[y] || !map->runes[y])
        {
            for (int i = 0; i <= y; i++)
            {
                free(map->grid[i]);
                free(map->runes[i]);
            }
            for (int i = y + 1; i < height; i++)
            {
                map->grid[i] = NULL;
                map->runes[i] = NULL;
            }
            free(map->grid);
            free(map->runes);
            map->grid = NULL;
            map->runes = NULL;
            return 0;
        }
    }
    return 1;
}

char map_random_cell(void)
{
    int roll = rand() % 100;
    if (roll < MAP_TREE_CHANCE)
    {
        return TREE_CHAR;
    }
    if (roll < MAP_TREE_CHANCE + MAP_ROCK_CHANCE)
    {
        return ROCK_CHAR;
    }
    return FLOOR_CHAR;
}

void map_place_stairs(Map *map)
{
    int placed = 0;

    /* Сначала пытаемся поставить U на случайную свободную клетку */
    for (int attempt = 0; attempt < 2000 && !placed; attempt++)
    {
        int x = 1 + rand() % (map->width - 2);
        int y = 1 + rand() % (map->height - 2);

        if (map->grid[y][x] == FLOOR_CHAR &&
            !(x == map->hero_x && y == map->hero_y))
        {
            map->stairs_up_x = x;
            map->stairs_up_y = y;
            map->grid[y][x] = STAIRS_UP_CHAR;
            placed = 1;
        }
    }

    /* Резервный поиск по карте, если случайные попытки не помогли */
    for (int y = 1; y < map->height - 1 && !placed; y++)
    {
        for (int x = 1; x < map->width - 1 && !placed; x++)
        {
            if (map->grid[y][x] == FLOOR_CHAR &&
                !(x == map->hero_x && y == map->hero_y))
            {
                map->stairs_up_x = x;
                map->stairs_up_y = y;
                map->grid[y][x] = STAIRS_UP_CHAR;
                placed = 1;
            }
        }
    }

    /* Гарантируем наличие U */
    for (int y = 1; y < map->height - 1 && !placed; y++)
    {
        for (int x = 1; x < map->width - 1 && !placed; x++)
        {
            if (!(x == map->hero_x && y == map->hero_y))
            {
                map->stairs_up_x = x;
                map->stairs_up_y = y;
                map->grid[y][x] = STAIRS_UP_CHAR;
                placed = 1;
            }
        }
    }
}
void map_place_runes(Map *map)
{
    for (int y = 1; y < map->height - 1; y++)
    {
        for (int x = 1; x < map->width - 1; x++)
        {
            if (map->grid[y][x] == FLOOR_CHAR &&
                !(x == map->hero_x && y == map->hero_y) &&
                !(x == map->stairs_up_x && y == map->stairs_up_y) &&
                rand() % 100 < MAP_RUNE_CHANCE)
            {
                map->runes[y][x] = 1;
            }
        }
    }
}

/* Прокладывает свободный коридор от героя до лестницы, убирая препятствия на пути */
static void map_clear_path_to_stairs(Map *map)
{
    int x = map->hero_x;
    int y = map->hero_y;

    while (x != map->stairs_up_x)
    {
        x += (map->stairs_up_x > x) ? 1 : -1;
        if (map->grid[y][x] != STAIRS_UP_CHAR)
            map->grid[y][x] = FLOOR_CHAR;
    }

    while (y != map->stairs_up_y)
    {
        y += (map->stairs_up_y > y) ? 1 : -1;
        if (map->grid[y][x] != STAIRS_UP_CHAR)
            map->grid[y][x] = FLOOR_CHAR;
    }
}

Map *map_create(int floor_number)
{
    Map *map = (Map *)malloc(sizeof(Map));
    if (!map)
    {
        printf("Ошибка: не удалось выделить память под карту.\n");
        return NULL;
    }
    memset(map, 0, sizeof(*map));

    int h = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);
    int w = MAP_MIN_SIZE + rand() % (MAP_MAX_SIZE - MAP_MIN_SIZE + 1);

    if (!map_alloc(map, h, w))
    {
        free(map);
        printf("Ошибка: не удалось выделить память под сетку карты.\n");
        return NULL;
    }

    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            if (y == 0 || y == h - 1 || x == 0 || x == w - 1)
            map->grid[y][x] = WALL_CHAR;
            else
            map->grid[y][x] = map_random_cell();
        }
    }

    map->hero_x = 1 + rand() % (w - 2);
    map->hero_y = 1 + rand() % (h - 2);
    map->grid[map->hero_y][map->hero_x] = HERO_CHAR;
    map->stairs_down_x = map->hero_x;
    map->stairs_down_y = map->hero_y;

    map_place_stairs(map);
    map_clear_path_to_stairs(map);
    map_place_runes(map);

    map->floor_number = floor_number;
    printf("Память карты выделена (адрес: %p, этаж %d)\n",
        (void *)map, floor_number);
    return map;
}

void map_destroy(Map *map)
{
    if (!map) return;

    if (map->grid)
    {
        for (int y = 0; y < map->height; y++) free(map->grid[y]);
        free(map->grid);
    }
    if (map->runes)
    {
        for (int y = 0; y < map->height; y++) free(map->runes[y]);
        free(map->runes);
    }

    printf("Память структуры по адресу %p освобождена\n", (void *)map);
    free(map);
}

int map_is_walkable(const Map *map, int x, int y)
{
    if (!map || x < 0 || x >= map->width || y < 0 || y >= map->height)
    return 0;
    char c = map->grid[y][x];
    return c != WALL_CHAR && c != TREE_CHAR && c != ROCK_CHAR;
}

int map_hero_on_exit(const Map *map)
{
    return map && map->hero_x == map->stairs_down_x &&
        map->hero_y == map->stairs_down_y;
}

/* Выбирает случайную свободную клетку без руны для телепортации. */
int map_teleport_to_empty_cell(Map *map, int excluded_x, int excluded_y)
{
    int available = 0;

    for (int y = 1; y < map->height - 1; y++)
    {
        for (int x = 1; x < map->width - 1; x++)
        {
            if (map->grid[y][x] == FLOOR_CHAR && !map->runes[y][x] &&
                !(x == excluded_x && y == excluded_y))
            {
                available++;
            }
        }
    }

    if (available == 0) return 0;

    int selected = rand() % available;
    for (int y = 1; y < map->height - 1; y++)
    {
        for (int x = 1; x < map->width - 1; x++)
        {
            if (map->grid[y][x] == FLOOR_CHAR && !map->runes[y][x] &&
                !(x == excluded_x && y == excluded_y))
            {
                if (selected == 0)
                {
                    map->hero_x = x;
                    map->hero_y = y;
                    map->grid[y][x] = HERO_CHAR;
                    printf("Руна телепортировала вас в другое место этажа!\n");
                    return 1;
                }
                selected--;
            }
        }
    }
    return 0;
}

/* Возвращает: 0 — стена, 1 — шаг/телепортация, 2 — переход на этаж */
int map_try_move(Map *map, int dx, int dy)
{
    if (!map) return 0;

    int nx = map->hero_x + dx;
    int ny = map->hero_y + dy;

    if (!map_is_walkable(map, nx, ny))
    {
        printf("Туда нельзя — стена или препятствие.\n");
        return 0;
    }

    int stepped_on_rune = map->runes[ny][nx];

    if (map->hero_x == map->stairs_down_x &&
        map->hero_y == map->stairs_down_y)
    {
        map->grid[map->hero_y][map->hero_x] = STAIRS_DOWN_CHAR;
    }
    else if (map->grid[map->hero_y][map->hero_x] == HERO_CHAR)
    {
        map->grid[map->hero_y][map->hero_x] = FLOOR_CHAR;
    }

    map->hero_x = nx;
    map->hero_y = ny;

    if (map->grid[ny][nx] == STAIRS_UP_CHAR)
    {
        map->grid[ny][nx] = HERO_CHAR;
        return 2;
    }

    if (stepped_on_rune)
    {
        map->runes[ny][nx] = 0;
        map->grid[ny][nx] = FLOOR_CHAR;
        if (!map_teleport_to_empty_cell(map, nx, ny))
        {
            map->grid[ny][nx] = HERO_CHAR;
            printf("Руна погасла, но свободного места для телепортации нет.\n");
        }
        return 1;
    }

    map->grid[ny][nx] = HERO_CHAR;
    return 1;
}
