#include "player.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Таблица имён предметов хранится внутри функции, поэтому глобальных переменных нет. */
static char (*item_names_table(void))[MAX_NAME_LEN]
{
    static char names[ITEM_COUNT][MAX_NAME_LEN] = {
        "Пусто", "Дерево", "Камень", "Семена", "Лопата",
        "Грабли", "Тяпка", "Телега", "Лейка", "Корзина"
    };
    return names;
}

/* Предмета по ID */
const char *player_item_name(int item_id)
{
    if (item_id < 0 || item_id >= ITEM_COUNT) return "Неизвестно";
    return item_names_table()[item_id];
}

/* Изменяет название предмета в таблице, если ID и имя корректны */
void player_set_item_name(int item_id, const char *name)
{
    if (item_id < 0 || item_id >= ITEM_COUNT || !name) return;
    strncpy(item_names_table()[item_id], name, MAX_NAME_LEN - 1);
    item_names_table()[item_id][MAX_NAME_LEN - 1] = '\0';
}

/* Поиск предмета по названию и возвращение его ID. */
int player_find_item_id(const char *name)
{
    if (!name) return -1;
    for (int i = 0; i < ITEM_COUNT; i++)
    {
        if (strcmp(item_names_table()[i], name) == 0) return i;
    }
    return -1;
}

/* Освобождает память, выделенную под персонажа. */
void player_destroy(Player *player)
{
    if (!player) return;

    /* ЛР7: фиксируем время сессии и выводим итоговую статистику */
    stats_add_play_time(&player->stats,
        difftime(time(NULL), player->session_start));
    stats_print(&player->stats);

    printf("Память структуры по адресу %p освобождена\n", (void *)player);
    free(player);
}

/* Создан ли персонаж */
int player_exists(const Player *player)
{
    if (!player)
    {
        printf("Сначала создайте персонажа (пункт меню [1])!\n");
        return 0;
    }
    return 1;
}

/* Выделяет память под персонажа, задаёт начальные характеристики и инвентарь */
Player *player_create(void)
{
    Player *p = (Player *)malloc(sizeof(Player));
    if (!p)
    {
        printf("Ошибка: не удалось выделить память под игрока.\n");
        return NULL;
    }

    memset(p, 0, sizeof(*p));
    buff_clear(&p->buff);

    /* ЛР7: обнуляем статистику и запускаем таймер сессии */
    stats_reset(&p->stats);
    p->session_start = time(NULL);

    printf("Введите имя фермера: ");
    if (!read_text(p->name, sizeof(p->name)) || p->name[0] == '\0')
    {
        strncpy(p->name, "Фермер", MAX_NAME_LEN - 1);
    }

    p->max_hp = BASE_MAX_HP;
    p->hp = BASE_MAX_HP;
    p->max_stamina = BASE_MAX_STAMINA;
    p->stamina = BASE_MAX_STAMINA;
    p->gold = START_GOLD;

    /* ЛР6: задаём начальную силу удара и защиту */
    p->attack = BASE_ATTACK;
    p->defense = BASE_DEFENSE;
    p->floor_attack_bonus = 0;
    p->floor_defense_bonus = 0;

    int start[INVENTORY_SIZE] = { 4, 6, 0, 2, 0, 3, 8, 0, 1, 0 };
    memcpy(p->inventory, start, sizeof(start));

    printf("Создан персонаж \"%s\" (адрес: %p)\n", p->name, (void *)p);
    return p;
}

/* Восстанавливает здоровье и выносливость персонажа до максимума */
void player_restore_full(Player *player)
{
    if (!player) return;
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
}

/* Добавляет указанное количество золота персонажу */
void player_add_gold(Player *player, int amount)
{
    if (!player || amount <= 0) return;
    player->gold += amount;
}

/* Снимает с персонажа заданный процент имеющегося золота */
void player_take_gold_percent(Player *player, int percent)
{
    if (!player || percent <= 0) return;
    int taken = player->gold * percent / 100;
    player->gold -= taken;
    printf("Списано золота: %d (осталось %d)\n", taken, player->gold);
}

/* Уменьшает здоровье персонажа на указанное количество урона */
void player_take_damage(Player *player, int dmg)
{
    if (!player || dmg <= 0) return;
    player->hp -= dmg;
    if (player->hp < 0) player->hp = 0;
}

/* Проверяет запас выносливости и списывает её при норм количестве */
int player_spend_stamina(Player *player, int amount)
{
    if (!player || amount <= 0) return 1;
    if (player->stamina < amount) return 0;
    player->stamina -= amount;
    return 1;
}

/* ЛР7: сброс статистики в ноль */
void stats_reset(Stats *s)
{
    if (!s) return;
    memset(s, 0, sizeof(*s));
}

/* ЛР7: красивый вывод статистики */
void stats_print(const Stats *s)
{
    if (!s) return;

    printf("\n===== СТАТИСТИКА ПЕРСОНАЖА =====\n");
    printf("Шагов сделано: %d\n", s->steps);
    printf("Деревьев добыто: %d\n", s->trees);
    printf("Камней добыто: %d\n", s->rocks);
    printf("Аптечек собрано: %d\n", s->heals);
    printf("Монстров побеждено: %d\n", s->monsters);
    printf("Максимальный достигнутый этаж: %d\n", s->max_floor);
    printf("Макс. нанесённый урон за удар: %d\n", s->max_damage_dealt);
    printf("Макс. полученный урон за удар: %d\n", s->max_damage_taken);

    if (s->min_floor_time > 0)
        printf("Рекорд скорости этажа: %d сек\n", s->min_floor_time);
    else
        printf("Рекорд скорости этажа: пока нет\n");

    int total = s->total_play_seconds;
    if (total < 0) total = 0;
    int hours = total / 3600;
    int minutes = (total % 3600) / 60;
    int seconds = total % 60;
    printf("Всего времени в игре: %d ч %d мин %d сек\n",
        hours, minutes, seconds);
}

/* ЛР7: инкременты счётчиков */
void stats_add_step(Stats *s) { if (s) s->steps++; }
void stats_add_tree(Stats *s) { if (s) s->trees++; }
void stats_add_rock(Stats *s) { if (s) s->rocks++; }
void stats_add_heal(Stats *s) { if (s) s->heals++; }
void stats_add_monster(Stats *s) { if (s) s->monsters++; }

/* ЛР7: обновление максимального этажа */
void stats_update_max_floor(Stats *s, int floor)
{
    if (!s) return;
    if (floor > s->max_floor)
        s->max_floor = floor;
}

/* ЛР7: обновление рекордов урона за один удар */
void stats_record_damage(Stats *s, int dealt, int taken)
{
    if (!s) return;
    if (dealt > s->max_damage_dealt)
        s->max_damage_dealt = dealt;
    if (taken > s->max_damage_taken)
        s->max_damage_taken = taken;
}

/* ЛР7: обновление рекорда скорости этажа */
void stats_record_floor_time(Stats *s, double seconds)
{
    if (!s || seconds < 0) return;
    int sec = (int)(seconds + 0.5);
    if (sec <= 0) return;
    if (s->min_floor_time == 0 || sec < s->min_floor_time)
        s->min_floor_time = sec;
}

/* ЛР7: накопление суммарного времени в игре */
void stats_add_play_time(Stats *s, double seconds)
{
    if (!s || seconds <= 0) return;
    s->total_play_seconds += (int)(seconds + 0.5);
}
