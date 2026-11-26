#ifndef MAP_H
#define MAP_H
#include "common.h"

/* Карта: структура и управление памятью */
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
