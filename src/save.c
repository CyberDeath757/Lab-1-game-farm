#include "save.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

/* ЛР7: удаление символов переноса строки */
static void strip_newline(char *s)
{
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r'))
        s[--len] = '\0';
}

/* ЛР7: строгий парсинг целого числа */
static int parse_int(const char *s, int *out)
{
    if (!s || !out) return 0;
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    while (*end == ' ' || *end == '\t') end++;
    if (s == end || *end != '\0' || errno == ERANGE ||
        v < -2147483647L - 1 || v > 2147483647L)
        return 0;
    *out = (int)v;
    return 1;
}

/* ЛР7: проверка существования файла сохранения */
int save_exists(const char *path)
{
    if (!path) return 0;
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    fclose(f);
    return 1;
}

/* ЛР7: сериализация профиля в текстовый файл (без указателей) */
int save_game(const Player *player, int day, int hour, const char *path)
{
    if (!player || !path) return 0;

    FILE *f = fopen(path, "w");
    if (!f) return 0;

    fprintf(f, "%s\n", SAVE_HEADER);
    fprintf(f, "NAME=%s\n", player->name);
    fprintf(f, "HP=%d\n", player->hp);
    fprintf(f, "MAX_HP=%d\n", player->max_hp);
    fprintf(f, "STAMINA=%d\n", player->stamina);
    fprintf(f, "MAX_STAMINA=%d\n", player->max_stamina);
    fprintf(f, "GOLD=%d\n", player->gold);
    fprintf(f, "ATTACK=%d\n", player->attack);
    fprintf(f, "DEFENSE=%d\n", player->defense);
    fprintf(f, "DAY=%d\n", day);
    fprintf(f, "HOUR=%d\n", hour);

    for (int i = 0; i < INVENTORY_SIZE; i++)
        fprintf(f, "INV_%d=%d\n", i, player->inventory[i]);

    /* ЛР7: статистика */
    fprintf(f, "STATS_STEPS=%d\n", player->stats.steps);
    fprintf(f, "STATS_TREES=%d\n", player->stats.trees);
    fprintf(f, "STATS_ROCKS=%d\n", player->stats.rocks);
    fprintf(f, "STATS_HEALS=%d\n", player->stats.heals);
    fprintf(f, "STATS_MONSTERS=%d\n", player->stats.monsters);
    fprintf(f, "STATS_MAX_FLOOR=%d\n", player->stats.max_floor);
    fprintf(f, "STATS_MAX_DEALT=%d\n", player->stats.max_damage_dealt);
    fprintf(f, "STATS_MAX_TAKEN=%d\n", player->stats.max_damage_taken);
    fprintf(f, "STATS_MIN_FLOOR_TIME=%d\n", player->stats.min_floor_time);
    fprintf(f, "STATS_TOTAL_TIME=%d\n", player->stats.total_play_seconds);

    fclose(f);
    return 1;
}

/* ЛР7: десериализация профиля с проверкой корректности */
int load_game(Player **player, int *day, int *hour, const char *path)
{
    if (!player || !day || !hour || !path) return 0;

    FILE *f = fopen(path, "r");
    if (!f) return 0;

    char line[MAX_INPUT_LEN];
    if (!fgets(line, sizeof(line), f))
    {
        fclose(f);
        return 0;
    }
    strip_newline(line);
    if (strcmp(line, SAVE_HEADER) != 0)
    {
        fclose(f);
        return 0;
    }

    Player *tmp = (Player *)malloc(sizeof(Player));
    if (!tmp)
    {
        fclose(f);
        return 0;
    }
    memset(tmp, 0, sizeof(*tmp));
    buff_clear(&tmp->buff);
    stats_reset(&tmp->stats);
    tmp->session_start = time(NULL);

    int day_v = -1;
    int hour_v = -1;
    int inv_count = 0;
    int stats_count = 0;
    int ok = 1;

    while (fgets(line, sizeof(line), f))
    {
        strip_newline(line);
        if (line[0] == '\0') continue;

        char *eq = strchr(line, '=');
        if (!eq) { ok = 0; break; }
        *eq = '\0';
        const char *key = line;
        const char *val = eq + 1;

        if (strcmp(key, "NAME") == 0)
        {
            if (val[0] == '\0') { ok = 0; break; }
            strncpy(tmp->name, val, MAX_NAME_LEN - 1);
            tmp->name[MAX_NAME_LEN - 1] = '\0';
        }
        else if (strcmp(key, "HP") == 0)
        { if (!parse_int(val, &tmp->hp)) { ok = 0; break; } }
        else if (strcmp(key, "MAX_HP") == 0)
        { if (!parse_int(val, &tmp->max_hp)) { ok = 0; break; } }
        else if (strcmp(key, "STAMINA") == 0)
        { if (!parse_int(val, &tmp->stamina)) { ok = 0; break; } }
        else if (strcmp(key, "MAX_STAMINA") == 0)
        { if (!parse_int(val, &tmp->max_stamina)) { ok = 0; break; } }
        else if (strcmp(key, "GOLD") == 0)
        { if (!parse_int(val, &tmp->gold)) { ok = 0; break; } }
        else if (strcmp(key, "ATTACK") == 0)
        { if (!parse_int(val, &tmp->attack)) { ok = 0; break; } }
        else if (strcmp(key, "DEFENSE") == 0)
        { if (!parse_int(val, &tmp->defense)) { ok = 0; break; } }
        else if (strcmp(key, "DAY") == 0)
        { if (!parse_int(val, &day_v)) { ok = 0; break; } }
        else if (strcmp(key, "HOUR") == 0)
        { if (!parse_int(val, &hour_v)) { ok = 0; break; } }
        else if (strncmp(key, "INV_", 4) == 0)
        {
            int idx = -1;
            if (!parse_int(key + 4, &idx)) { ok = 0; break; }
            if (idx < 0 || idx >= INVENTORY_SIZE) { ok = 0; break; }
            if (!parse_int(val, &tmp->inventory[idx])) { ok = 0; break; }
            inv_count++;
        }
        else if (strcmp(key, "STATS_STEPS") == 0)
        { if (!parse_int(val, &tmp->stats.steps)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_TREES") == 0)
        { if (!parse_int(val, &tmp->stats.trees)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_ROCKS") == 0)
        { if (!parse_int(val, &tmp->stats.rocks)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_HEALS") == 0)
        { if (!parse_int(val, &tmp->stats.heals)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_MONSTERS") == 0)
        { if (!parse_int(val, &tmp->stats.monsters)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_MAX_FLOOR") == 0)
        { if (!parse_int(val, &tmp->stats.max_floor)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_MAX_DEALT") == 0)
        { if (!parse_int(val, &tmp->stats.max_damage_dealt)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_MAX_TAKEN") == 0)
        { if (!parse_int(val, &tmp->stats.max_damage_taken)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_MIN_FLOOR_TIME") == 0)
        { if (!parse_int(val, &tmp->stats.min_floor_time)) { ok = 0; break; } stats_count++; }
        else if (strcmp(key, "STATS_TOTAL_TIME") == 0)
        { if (!parse_int(val, &tmp->stats.total_play_seconds)) { ok = 0; break; } stats_count++; }
        else
        {
            ok = 0;
            break;
        }
    }
    fclose(f);

    if (!ok || inv_count != INVENTORY_SIZE || stats_count != 10)
    {
        free(tmp);
        return 0;
    }

    /* ЛР7: проверка диапазонов */
    if (tmp->max_hp <= 0 || tmp->hp < 0 || tmp->hp > tmp->max_hp ||
        tmp->max_stamina <= 0 || tmp->stamina < 0 ||
        tmp->stamina > tmp->max_stamina ||
        tmp->gold < 0 || tmp->attack < 0 || tmp->defense < 0 ||
        day_v < 1 || hour_v < 0 || hour_v > 23)
    {
        free(tmp);
        return 0;
    }

    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        if (tmp->inventory[i] < 0 || tmp->inventory[i] >= ITEM_COUNT)
        {
            free(tmp);
            return 0;
        }
    }

    if (tmp->stats.steps < 0 || tmp->stats.trees < 0 ||
        tmp->stats.rocks < 0 || tmp->stats.heals < 0 ||
        tmp->stats.monsters < 0 || tmp->stats.max_floor < 0 ||
        tmp->stats.max_damage_dealt < 0 || tmp->stats.max_damage_taken < 0 ||
        tmp->stats.min_floor_time < 0 || tmp->stats.total_play_seconds < 0)
    {
        free(tmp);
        return 0;
    }

    /* ЛР7: заменяем старого персонажа новым */
    if (*player)
        player_destroy(*player);
    *player = tmp;
    *day = day_v;
    *hour = hour_v;
    return 1;
}
