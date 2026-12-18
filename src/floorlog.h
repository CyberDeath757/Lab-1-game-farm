#ifndef FLOORLOG_H
#define FLOORLOG_H

#include <stdio.h>
#include <time.h>

/* ЛР7 (вариант 2): хронометраж этажа */
#define FLOORLOG_NAME_MAX 128
#define FLOORLOG_PATH_MAX 256

typedef struct FloorLog {
    FILE *file;
    time_t start_time;
    int active;
} FloorLog;

/* ЛР7: открыть лог этажа, записать событие, закрыть */
int floorlog_open(FloorLog *log, const char *hero_name, int floor_number);
void floorlog_event(FloorLog *log, const char *event);
void floorlog_close(FloorLog *log);

#endif
