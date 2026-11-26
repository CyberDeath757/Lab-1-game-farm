#ifndef MAP_H
#define MAP_H

#include "utils.h"

#define MAP_MIN_SIZE 7
#define MAP_MAX_SIZE 15
#define MAP_TREE_CHANCE 15
#define MAP_ROCK_CHANCE 10
#define MAP_RUNE_CHANCE 8
#define MAP_PLACE_ATTEMPTS 2000

#define WALL_CHAR '#'
#define FLOOR_CHAR '.'
#define HERO_CHAR '@'
#define STAIRS_CHAR 'U'
#define TREE_CHAR 'T'
#define ROCK_CHAR 'R'
#define RUNE_CHAR '^'

typedef struct Map
{
    char **grid;
    int **runes;
    int width;
    int height;
    int hero_x;
    int hero_y;
    int stairs_x;
    int stairs_y;
    int floor_number;
} Map;

Map *map_create(int floor_number);
void map_destroy(Map *map);
int map_is_walkable(const Map *map, int x, int y);
int map_hero_on_exit(const Map *map);
int map_try_move(Map *map, int dx, int dy);

#endif
