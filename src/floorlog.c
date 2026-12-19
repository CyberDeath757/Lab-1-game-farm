#include "floorlog.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <errno.h>
#include <wchar.h>

#ifdef _WIN32
#include <direct.h>
#include <windows.h>
#define MKDIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MKDIR(path) mkdir(path, 0755)
#endif

/* ЛР7 (вариант 2): папка для логов */
#define LOGS_DIR "logs"

/* ЛР7: безопасное имя героя для имени файла */
static void sanitize_name(const char *src, char *dest, int dest_size)
{
    int out = 0;
    if (!src || dest_size <= 0)
    {
        if (dest_size > 0) dest[0] = '\0';
        return;
    }
    for (int i = 0; src[i] != '\0' && out < dest_size - 1; i++)
    {
        unsigned char c = (unsigned char)src[i];
        if (isalnum(c) || c == '_' || c == '-' || c >= 0x80)
            dest[out++] = (char)c;
        else
            dest[out++] = '_';
    }
    dest[out] = '\0';
}

/* ЛР7: открытие файла с UTF-8 путём (для Windows) */
static FILE *open_file_utf8(const char *path, const char *mode)
{
#ifdef _WIN32
    wchar_t wpath[FLOORLOG_PATH_MAX];
    wchar_t wmode[16];
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wpath, FLOORLOG_PATH_MAX);
    MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 16);
    return _wfopen(wpath, wmode);
#else
    return fopen(path, mode);
#endif
}

/* ЛР7: создаёт лог-файл вида logs/<ВремяСтарта>_<Имя>_ЭтажN.txt */
int floorlog_open(FloorLog *log, const char *hero_name, int floor_number)
{
    if (!log) return 0;
    log->file = NULL;
    log->start_time = 0;
    log->active = 0;

    MKDIR(LOGS_DIR);

    char safe_name[FLOORLOG_NAME_MAX];
    sanitize_name(hero_name ? hero_name : "Fermer",
        safe_name, sizeof(safe_name));

    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char timebuf[32];
    strftime(timebuf, sizeof(timebuf), "%Y%m%d_%H%M%S", tm_info);

    char path[FLOORLOG_PATH_MAX];
    int suffix = 0;

    /* ЛР7: если файл с таким именем уже есть, добавляем номер */
    do
    {
        if (suffix == 0)
            snprintf(path, sizeof(path), "%s/%s_%s_Этаж%d.txt",
                LOGS_DIR, timebuf, safe_name, floor_number);
        else
            snprintf(path, sizeof(path), "%s/%s_%s_Этаж%d_%d.txt",
                LOGS_DIR, timebuf, safe_name, floor_number, suffix);

        FILE *check = open_file_utf8(path, "r");
        if (!check) break;
        fclose(check);
        suffix++;
    } while (suffix < 10000);

    if (suffix >= 10000) return 0;

    log->file = open_file_utf8(path, "w");
    if (!log->file) return 0;
    log->start_time = now;
    log->active = 1;
    return 1;
}

/* ЛР7: запись события с относительным временем mm:ss */
void floorlog_event(FloorLog *log, const char *event)
{
    if (!log || !log->active || !log->file || !event) return;

    double elapsed = difftime(time(NULL), log->start_time);
    int total = (int)elapsed;
    if (total < 0) total = 0;
    int minutes = total / 60;
    int seconds = total % 60;

    fprintf(log->file, "%02d:%02d %s\n", minutes, seconds, event);
    fflush(log->file);
}

/* ЛР7: закрытие лога */
void floorlog_close(FloorLog *log)
{
    if (!log) return;
    if (log->file)
    {
        fclose(log->file);
        log->file = NULL;
    }
    log->active = 0;
}
