#ifndef MAP_H
#define MAP_H

/* Карта */
#define MAP_MIN_SIZE 7
#define MAP_MAX_SIZE 15
#define GOLD_BASE_MULT 10
#define FLOOR_STAMINA_COST 5
#define STEP_STAMINA_COST 1
#define MAP_TREE_CHANCE 15
#define MAP_ROCK_CHANCE 10
#define MAP_RUNE_CHANCE 8

/* Символы клеток карты */
#define WALL_CHAR '#'
#define FLOOR_CHAR '.'
#define HERO_CHAR '@'
#define STAIRS_UP_CHAR 'U'
#define STAIRS_DOWN_CHAR 'D'
#define TREE_CHAR 'T'
#define ROCK_CHAR 'R'
#define RUNE_CHAR '^'

/* Карта: структура и управление памятью */
typedef struct Map {
    char **grid;
    int **runes;
    int width;
    int height;
    int hero_x;
    int hero_y;
    int stairs_up_x;
    int stairs_up_y;
    int stairs_down_x;
    int stairs_down_y;
    int floor_number;
} Map;

int map_alloc(Map *map, int height, int width);
char map_random_cell(void);
void map_place_stairs(Map *map);
void map_place_runes(Map *map);
Map *map_create(int floor_number);
void map_destroy(Map *map);
int map_is_walkable(const Map *map, int x, int y);
int map_hero_on_exit(const Map *map);
int map_teleport_to_empty_cell(Map *map, int excluded_x, int excluded_y);
int map_try_move(Map *map, int dx, int dy);

#endif
