#include "utils.h"
#include "effects.h"
#include "entity.h"
#include "save.h"
#include "floorlog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

/* Считывает строку из консоли и удаляет символы переноса строки */
int read_text(char *text, int size)
{
#ifdef _WIN32
    wchar_t wide_text[MAX_INPUT_LEN];
    char utf8_text[MAX_INPUT_LEN * 4];
    DWORD read_count;
    HANDLE input = GetStdHandle(STD_INPUT_HANDLE);

    if (!ReadConsoleW(input, wide_text, MAX_INPUT_LEN - 1, &read_count, NULL))
    {
        text[0] = '\0';
        return 0;
    }
    while (read_count > 0 &&
        (wide_text[read_count - 1] == L'\n' ||
        wide_text[read_count - 1] == L'\r'))
    {
        read_count--;
    }
    wide_text[read_count] = L'\0';

    int bytes = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        wide_text, -1,
        utf8_text, sizeof(utf8_text), NULL, NULL);
    if (bytes == 0 || bytes > size)
    {
        text[0] = '\0';
        return 0;
    }
    memcpy(text, utf8_text, bytes);
    return 1;
#else
    if (fgets(text, size, stdin) == NULL)
    {
        text[0] = '\0';
        return 0;
    }
    size_t len = strlen(text);
    while (len > 0 && (text[len - 1] == '\n' || text[len - 1] == '\r'))
    {
        text[--len] = '\0';
    }
    return 1;
#endif
}

/* Считывает целое число и проверяет корректность введённого значения */
int read_number(const char *prompt, int *number)
{
    char input[MAX_INPUT_LEN];
    char *end;
    long value;

    printf("%s", prompt);
    if (!read_text(input, sizeof(input))) return 0;

    errno = 0;
    value = strtol(input, &end, 10);
    while (*end == ' ' || *end == '\t') end++;

    if (input == end || *end != '\0' || errno == ERANGE ||
        value < -2147483647L - 1 || value > 2147483647L)
    {
        return 0;
    }
    *number = (int)value;
    return 1;
}

/* Считывает число и проверяет, входит ли оно в заданный диапазон */
int read_number_in_range(const char *prompt, int *number, int min, int max)
{
    int value;
    if (!read_number(prompt, &value)) return 0;
    if (value < min || value > max) return 0;
    *number = value;
    return 1;
}

/* ЛР7: чтение пункта меню с поддержкой клавиш S/L/P */
int read_menu_choice(const char *prompt, int *choice)
{
    char input[MAX_INPUT_LEN];
    printf("%s", prompt);
    if (!read_text(input, sizeof(input))) return 0;

    char *p = input;
    while (*p == ' ' || *p == '\t') p++;

    if ((p[0] == 's' || p[0] == 'S') && p[1] == '\0')
    { *choice = MENU_SAVE; return 1; }
    if ((p[0] == 'l' || p[0] == 'L') && p[1] == '\0')
    { *choice = MENU_LOAD; return 1; }
    if ((p[0] == 'p' || p[0] == 'P') && p[1] == '\0')
    { *choice = MENU_STATS; return 1; }

    char *end;
    errno = 0;
    long value = strtol(p, &end, 10);
    while (*end == ' ' || *end == '\t') end++;
    if (p == end || *end != '\0' || errno == ERANGE ||
        value < -2147483647L - 1 || value > 2147483647L)
        return 0;
    *choice = (int)value;
    return 1;
}

/* Загружает названия предметов из файла и сохраняет их в таблице предметов */
void load_items(void)
{
    FILE *file = fopen(ITEMS_FILE, "r");
    if (!file)
    {
        printf("Предупреждение: %s не найден. Имена по умолчанию.\n", ITEMS_FILE);
        return;
    }

    char line[256];
    int loaded = 0;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        int item_id;
        char item_name[MAX_NAME_LEN];
        if (sscanf(line, "%d %63s", &item_id, item_name) == 2)
        {
            if (item_id >= 0 && item_id < ITEM_COUNT)
            {
                player_set_item_name(item_id, item_name);
                loaded++;
            }
        }
    }
    fclose(file);

    if (loaded > 0)
        printf("Каталог предметов загружен (%d шт.).\n", loaded);
    else
        printf("Предупреждение: каталог пуст или неверный формат.\n");
}

/* Прибавляет указанное количество часов и обновляет игровой день */
void advance_time(int *day, int *hour, int hours)
{
    *hour += hours;
    while (*hour >= 24)
    {
        *hour -= 24;
        (*day)++;
    }
}

/* Вычисляет, сколько часов осталось до наступления ночи */
int hours_until_night(int hour)
{
    if (hour == NIGHT_HOUR) return 0;
    if (hour > NIGHT_HOUR) return 24 - hour + NIGHT_HOUR;
    return NIGHT_HOUR - hour;
}

/* Главное меню и подменю */

/* Проверяет персонажа и выводит его характеристики и время */
void player_print_card(const Player *player, int day, int hour)
{
    if (!player_exists(player)) return;

    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    char timebuf[64];
    strftime(timebuf, sizeof(timebuf), "%d.%m.%Y %H:%M", tm_info);

    printf("\n===== КАРТОЧКА ПЕРСОНАЖА =====\n");
    printf("Имя: %s\n", player->name);
    printf("HP: %d / %d\n", player->hp, player->max_hp);
    printf("Выносливость: %d / %d\n", player->stamina, player->max_stamina);
    printf("Золото: %d\n", player->gold);
    printf("Сила атаки: %d | Защита: %d\n",
        player->attack, player->defense);
    printf("Временные бонусы этажа: атака %+d | защита %+d\n",
        player->floor_attack_bonus, player->floor_defense_bonus);
    printf("Координаты: (%d, %d)\n", player->x, player->y);
    printf("Игровое время: День %d, %02d:00\n", day, hour);
    printf("Реальное время: %s\n", timebuf);
    buff_print(&player->buff);
    printf("Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        printf("  Слот %d: ID %d (%s)\n",
            i, player->inventory[i], player_item_name(player->inventory[i]));
    }
}

/* Обрабатывает создание или пересоздание персонажа через главное меню */
void menu_create(Player **player)
{
    if (*player != NULL)
    {
        int confirm;
        printf("Персонаж \"%s\" уже существует. Удалить и создать нового?\n",
            (*player)->name);
        if (!read_number_in_range("1 - Да, 0 - Нет: ", &confirm, 0, 1))
        {
            printf("Отменено.\n");
            return;
        }
        if (!confirm)
        {
            printf("Отменено.\n");
            return;
        }
        player_destroy(*player);
        *player = NULL;
    }
    *player = player_create();
}

/* Показывает действия со временем и выполняет выбранное ожидание или сон */
void menu_time(int *day, int *hour, Player *player)
{
    int choice;
    printf("\n===== ВРЕМЯ =====\n");
    printf("1 - Посмотреть на часы\n");
    printf("2 - Пропустить время\n");
    printf("3 - Отдохнуть (лечь спать)\n");

    if (!read_number("Выберите действие: ", &choice))
    {
        printf("Ошибка: нужно ввести число.\n");
        return;
    }

    switch (choice)
    {
    case 1:
        printf("Сейчас день %d, %02d:00\n", *day, *hour);
        break;

    case 2:
    {
        int hours;
        if (!read_number_in_range("Сколько часов ждать (1..24)? ",
            &hours, 1, 24))
        {
            printf("Ошибка: введите число от 1 до 24.\n");
            break;
        }
        int limit = hours_until_night(*hour);
        if (hours > limit)
        {
            printf("Нельзя: после 02:00 ночи нужно спать. Максимум %d ч.\n",
                limit);
            break;
        }
        advance_time(day, hour, hours);
        printf("Прошло %d ч. Сейчас день %d, %02d:00\n", hours, *day, *hour);
        break;
    }

    case 3:
        (*day)++;
        *hour = START_HOUR;
        if (player)
        {
            player_restore_full(player);
            printf("Вы отдохнули. HP и выносливость восстановлены.\n");
        }
        printf("Наступил день %d, %02d:00\n", *day, *hour);
        break;

    default:
        printf("Неизвестный пункт.\n");
    }
}

/* Проверяет наличие персонажа и выводит содержимое его инвентаря */
void menu_inventory(const Player *player)
{
    if (!player_exists(player)) return;
    printf("\n===== ИНВЕНТАРЬ =====\n");
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        printf("Слот %d: ID %d (%s)\n",
            i, player->inventory[i], player_item_name(player->inventory[i]));
    }
}

/* Проверяет введённые слот и ID, затем помещает предмет в инвентарь */
void menu_put_item(Player *player)
{
    if (!player_exists(player)) return;

    int slot, item_id;
    if (!read_number_in_range("Номер слота (0..9): ", &slot, 0, INVENTORY_SIZE - 1))
    {
        printf("Ошибка: слот должен быть 0..9.\n");
        return;
    }
    if (!read_number_in_range("ID предмета (0..9): ", &item_id, 0, ITEM_COUNT - 1))
    {
        printf("Ошибка: ID должен быть 0..9.\n");
        return;
    }
    player->inventory[slot] = item_id;
    printf("В слот %d добавлен: %s\n", slot, player_item_name(item_id));
}

/* Проверяет номер слота и удаляет предмет из выбранной ячейки инвентаря */
void menu_drop_slot(Player *player)
{
    if (!player_exists(player)) return;

    int slot;
    if (!read_number_in_range("Номер слота (0..9): ", &slot, 0, INVENTORY_SIZE - 1))
    {
        printf("Ошибка: слот должен быть 0..9.\n");
        return;
    }
    printf("Удалён предмет: %s\n", player_item_name(player->inventory[slot]));
    player->inventory[slot] = 0;
}

/* Подсчитывает предметы в инвентаре и определяет самый частый ресурс */
void menu_favorite(const Player *player)
{
    if (!player_exists(player)) return;

    int favorite_id = 0, max_count = 0;
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        if (player->inventory[i] == 0) continue;
        int cnt = 0;
        for (int j = 0; j < INVENTORY_SIZE; j++)
        {
            if (player->inventory[j] == player->inventory[i]) cnt++;
        }
        if (cnt > max_count)
        {
            max_count = cnt;
            favorite_id = player->inventory[i];
        }
    }

    if (favorite_id == 0)
    {
        printf("В инвентаре нет предметов.\n");
    }
    else if (max_count == 1)
    {
        printf("Все предметы встречаются по одному разу.\n");
    }
    else
    {
        printf("Любимый ресурс: %s (ID %d), шт: %d\n",
            player_item_name(favorite_id), favorite_id, max_count);
    }
}

/* Ищет предмет по названию и показывает его количество в инвентаре */
void menu_find_item(const Player *player)
{
    if (!player_exists(player)) return;

    char search_name[MAX_NAME_LEN];
    int search_id = -1, found_slot = 0;

    printf("Введите название предмета: ");
    if (!read_text(search_name, sizeof(search_name)))
    {
        printf("Ошибка чтения названия.\n");
        return;
    }

    for (int i = 0; i < ITEM_COUNT; i++)
    {
        if (strcmp(player_item_name(i), search_name) == 0)
        {
            search_id = i;
            break;
        }
    }

    if (search_id == -1)
    {
        printf("Такого предмета нет в каталоге.\n");
        return;
    }

    printf("Предмет \"%s\": ", player_item_name(search_id));
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        if (player->inventory[i] == search_id)
        {
            printf("слот %d ", i);
            found_slot = 1;
        }
    }
    if (!found_slot) printf("в инвентаре отсутствует");
    printf("\n");
}

/* Удаляет из инвентаря все предметы с указанным ID */
void menu_drop_id(Player *player)
{
    if (!player_exists(player)) return;

    int item_id, cleared = 0;
    if (!read_number_in_range("ID для удаления (1..9): ", &item_id, 1, ITEM_COUNT - 1))
    {
        printf("Ошибка: ID должен быть 1..9.\n");
        return;
    }
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        if (player->inventory[i] == item_id)
        {
            player->inventory[i] = 0;
            cleared++;
        }
    }
    printf("Очищено слотов: %d\n", cleared);
}

/* Записывает текущее состояние персонажа и время в файл дневника */
static void write_diary(const Player *player, int day, int hour)
{
    FILE *file = fopen(DIARY_FILE, "a");
    if (!file)
    {
        printf("Ошибка: не удалось открыть %s для записи.\n", DIARY_FILE);
        return;
    }

    fprintf(file, "===== Дневник фермера =====\n");
    fprintf(file, "Фермер: %s\n", player->name);
    fprintf(file, "День %d, %02d:00\n", day, hour);
    fprintf(file, "HP: %d/%d, Выносливость: %d/%d, Золото: %d\n",
        player->hp, player->max_hp,
        player->stamina, player->max_stamina,
        player->gold);
    fprintf(file, "Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        fprintf(file, "  Слот %d: ID %d (%s)\n",
            i, player->inventory[i], player_item_name(player->inventory[i]));
    }
    fprintf(file, "\n");
    fclose(file);
    printf("Состояние записано в %s\n", DIARY_FILE);
}

/* Проверяет персонажа и запускает запись его состояния в дневник */
void menu_diary(const Player *player, int day, int hour)
{
    if (!player_exists(player)) return;
    write_diary(player, day, hour);
}

/* Проверяет, содержится ли слово в строке */
static int contains_word_ci(const char *line, const char *word)
{
    size_t word_len = strlen(word);
    if (word_len == 0) return 0;

    for (const char *p = line; *p != '\0'; p++)
    {
        size_t i = 0;
        while (i < word_len && p[i] != '\0' &&
            tolower((unsigned char)p[i]) ==
            tolower((unsigned char)word[i]))
        {
            i++;
        }
        if (i == word_len) return 1;
    }
    return 0;
}

static void wrap_word_in_brackets(const char *src, const char *word,
    char *dest, int dest_size)
{
    size_t word_len = strlen(word);
    int out = 0;

    if (word_len == 0 || dest_size <= 0)
    {
        dest[0] = '\0';
        return;
    }

    for (size_t i = 0; src[i] != '\0' && out < dest_size - 1;)
    {
        int match = 1;
        for (size_t j = 0; j < word_len; j++)
        {
            if (src[i + j] == '\0' ||
                tolower((unsigned char)src[i + j]) !=
                tolower((unsigned char)word[j]))
            {
                match = 0;
                break;
            }
        }
        if (match)
        {
            if (out < dest_size - 1) dest[out++] = '[';
            for (size_t j = 0; j < word_len && out < dest_size - 1; j++)
                dest[out++] = src[i + j];
            if (out < dest_size - 1) dest[out++] = ']';
            i += word_len;
        }
        else
        {
            dest[out++] = src[i++];
        }
    }
    dest[out] = '\0';
}

/* Читает старые записи, ищет заданное слово и сохраняет найденные строки в файл */
static void process_encyclopedia(const char *search_word)
{
    FILE *in = fopen(SEARCH_FILE, "r");
    if (!in)
    {
        printf("Ошибка: не удалось открыть %s.\n", SEARCH_FILE);
        return;
    }

    FILE *out = fopen(OUTPUT_FILE, "w");
    if (!out)
    {
        printf("Ошибка: не удалось открыть %s для записи.\n", OUTPUT_FILE);
        fclose(in);
        return;
    }

    char line[MAX_ARTICLE_LEN];
    int line_number = 0;
    int found_count = 0;

    printf("\n===== РЕЗУЛЬТАТЫ ПОИСКА =====\n");
    while (fgets(line, sizeof(line), in) != NULL)
    {
        line_number++;
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';

        if (!contains_word_ci(line, search_word)) continue;

        char wrapped[MAX_ARTICLE_LEN];
        wrap_word_in_brackets(line, search_word, wrapped, sizeof(wrapped));
        printf("Статья %d: %s\n", line_number, wrapped);
        fprintf(out, "Статья %d: %s\n", line_number, wrapped);
        found_count++;
    }

    if (found_count == 0)
    {
        printf("Статей с таким словом не найдено.\n");
        fprintf(out, "Статей с таким словом не найдено.\n");
    }
    else
    {
        printf("Всего найдено статей: %d\n", found_count);
    }

    fclose(in);
    fclose(out);
    printf("Результат сохранён в %s\n", OUTPUT_FILE);
}

/* Запрашивает слово для поиска и запускает расшифровку записей */
void menu_encyclopedia(void)
{
    char search_word[MAX_NAME_LEN];
    printf("Введите поисковое слово: ");
    if (!read_text(search_word, sizeof(search_word)) || search_word[0] == '\0')
    {
        printf("Ошибка: пустое поисковое слово.\n");
        return;
    }
    process_encyclopedia(search_word);
}

/* Поход по карте */

/* Выводит карту на экран, отмечая героя, руны и игровые клетки */
/* Начало изменений ЛР6 */
/* ЛР6: отображает карту, героя, сущности, руны и последнее событие */
static void map_render(const Map *map, const Player *player, int day, int hour,
    Entity *entities, int entity_count, const char *last_event)
{
    if (!map) return;

    printf("\n===== ЭТАЖ %d =====\n", map->floor_number);
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Атака: %d | Защита: %d | Время: День %d, %02d:00\n",
        player->hp, player->max_hp,
        player->stamina, player->max_stamina,
        player->gold,
        player->attack + player->floor_attack_bonus,
        player->defense + player->floor_defense_bonus,
        day, hour);
    buff_print(&player->buff);
    printf("W/A/S/D — шаг или действие, Q — домой (только на D), ^ — руна-телепорт\n\n");

    for (int y = 0; y < map->height; y++)
    {
        for (int x = 0; x < map->width; x++)
        {
            if (map->hero_x == x && map->hero_y == y)
            {
                putchar(HERO_CHAR);
                continue;
            }

            Entity *entity = entity_find(entities, entity_count, x, y);
            if (entity)
            {
                putchar(entity->symbol);
                continue;
            }

            if (map->runes[y][x])
                putchar(RUNE_CHAR);
            else
                putchar(map->grid[y][x]);
        }
        putchar('\n');
    }

    printf("\nПоследнее событие: %s\n\n",
        (last_event && last_event[0] != '\0') ? last_event : "Пока ничего не произошло");
}

/* Считывает направление движения героя и преобразует его в координатный шаг */
static int ask_direction(int *dx, int *dy)
{
    char input[MAX_INPUT_LEN];
    printf("Направление (W/A/S/D, Q — домой на D): ");
    if (!read_text(input, sizeof(input))) return -1;

    char c = 0;
    for (int i = 0; input[i] != '\0'; i++)
    {
        if (input[i] != ' ' && input[i] != '\t')
        {
            c = (char)tolower((unsigned char)input[i]);
            break;
        }
    }

    *dx = 0;
    *dy = 0;

    switch (c)
    {
    case 'w': *dy = -1; return 1;
    case 's': *dy = 1; return 1;
    case 'a': *dx = -1; return 1;
    case 'd': *dx = 1; return 1;
    case 'q': return 0;
    default:
        printf("Неизвестное направление. Используйте W/A/S/D или Q.\n");
        return -1;
    }
}

/*
 * ЛР7: очистка этажа.
 * Рекорд скорости этажа здесь НЕ пишется (иначе эвакуация затирала бы
 * рекорд). Он фиксируется в run_adventure только при переходе на этаж.
 */
static void adventure_cleanup(Map **map, Entity **entities, int *entity_count,
    int day, int floor_number, int resources_collected, int monsters_defeated,
    FloorLog *floor_log)
{
    if (floor_log && floor_log->active)
        floorlog_close(floor_log);
    entity_write_trip_diary(day, floor_number,
        resources_collected, monsters_defeated);
    entity_destroy(entities, entity_count);
    map_destroy(*map);
    *map = NULL;
}

/* Проверяет запас сил после действия и запускает экстренную эвакуацию */
static int adventure_check_stamina(Player *player)
{
    if (player->stamina > 0) return 1;

    printf("Выносливость закончилась — вас эвакуируют!\n");
    player_take_gold_percent(player, 50);
    return 0;
}

/* Выполняет обычный шаг и обрабатывает эффекты ЛР5 */
static int adventure_process_step(Player *player)
{
    int stamina_cost = STEP_STAMINA_COST;
    if (buff_doubles_stamina_cost(&player->buff)) stamina_cost *= 2;
    if (buff_makes_step_free(&player->buff)) stamina_cost = 0;

    if (stamina_cost > 0 && !player_spend_stamina(player, stamina_cost))
    {
        printf("Выносливость на нуле — вы падаете без сил!\n");
        player_take_gold_percent(player, 50);
        return 0;
    }

    if (!adventure_check_stamina(player)) return 0;

    int dmg = buff_damage_per_step(&player->buff);
    if (dmg > 0)
    {
        player_take_damage(player, dmg);
        printf("Отравление: -%d HP\n", dmg);
    }

    buff_tick(&player->buff);
    buff_try_random(&player->buff);

    if (player->hp <= 0)
    {
        printf("Вы потеряли сознание! Спасатели доставили вас домой.\n");
        player_take_gold_percent(player, 50);
        return 0;
    }
    return 1;
}

/* Возвращает: 1 — штатный выход, 0 — эвакуация */
/* Запускает игровой цикл приключения и обрабатывает перемещение, эффекты и переходы */
/* Запускает игровой цикл приключения с обработкой шагов и сущностей */
static int run_adventure(Player *player, int *day, int *hour)
{
    int floor_number = 1;
    int resources_collected = 0;
    int monsters_defeated = 0;
    char last_event[256] = "Вы вошли на этаж";

    Map *map = map_create(floor_number);
    if (!map) return 0;

    int entity_count = 0;
    Entity *entities = entity_generate(map, floor_number, &entity_count);
    if (!entities)
    {
        map_destroy(map);
        return 0;
    }

    player->x = map->hero_x;
    player->y = map->hero_y;

    /* ЛР7: инициализация статистики и хронометража этажа */
    stats_update_max_floor(&player->stats, floor_number);
    time_t floor_start = time(NULL);
    FloorLog floor_log;
    floorlog_open(&floor_log, player->name, floor_number);
    char log_buf[256];
    snprintf(log_buf, sizeof(log_buf), "Появились на клетке (%d, %d)",
        map->hero_x, map->hero_y);
    floorlog_event(&floor_log, log_buf);

    while (1)
    {
        map_render(map, player, *day, *hour,
            entities, entity_count, last_event);

        int dx, dy;
        int dir = ask_direction(&dx, &dy);

        if (dir == 0)
        {
            if (map_hero_on_exit(map))
            {
                printf("Вы вышли из приключения штатно, золото при вас.\n");
                adventure_cleanup(&map, &entities, &entity_count,
                    *day, floor_number, resources_collected,
                    monsters_defeated, &floor_log);
                return 1;
            }
            printf("Домой можно вернуться только с лестницы D.\n");
            continue;
        }
        if (dir < 0) continue;

        int target_x = map->hero_x + dx;
        int target_y = map->hero_y + dy;
        Entity *target = NULL;

        if (target_x >= 0 && target_x < map->width &&
            target_y >= 0 && target_y < map->height)
            target = entity_find(entities, entity_count, target_x, target_y);

        if (target)
        {
            if (!player_spend_stamina(player, ENTITY_ACTION_STAMINA))
            {
                printf("Не хватает выносливости для активного действия.\n");
                continue;
            }

            EntityResult result = entity_interact(target, player, map,
                floor_number, last_event, sizeof(last_event));

            /* ЛР7: статистика и лог по результату взаимодействия */
            if (result == ENTITY_RESULT_RESOURCE_COLLECTED)
            {
                resources_collected++;
                if (target->type == ENT_TREE)
                {
                    stats_add_tree(&player->stats);
                    snprintf(log_buf, sizeof(log_buf), "Добыт ресурс: Дерево");
                }
                else if (target->type == ENT_ROCK)
                {
                    stats_add_rock(&player->stats);
                    snprintf(log_buf, sizeof(log_buf), "Добыт ресурс: Камень");
                }
                floorlog_event(&floor_log, log_buf);
            }
            if (result == ENTITY_RESULT_HEAL)
            {
                stats_add_heal(&player->stats);
                floorlog_event(&floor_log, "Собрана аптечка");
            }
            if (result == ENTITY_RESULT_MONSTER_KILLED)
            {
                monsters_defeated++;
                stats_add_monster(&player->stats);
                int reward = ENTITY_MONSTER_GOLD_BASE * floor_number;
                snprintf(log_buf, sizeof(log_buf),
                    "Побеждён монстр, получено %d золота", reward);
                floorlog_event(&floor_log, log_buf);
            }

            player->x = map->hero_x;
            player->y = map->hero_y;

            if (result == ENTITY_RESULT_EVACUATED ||
                player->hp <= 0 || player->stamina <= 0)
            {
                if (player->hp > 0 && player->stamina <= 0)
                    player_take_gold_percent(player, 50);
                printf("Приключение завершено экстренной эвакуацией.\n");
                adventure_cleanup(&map, &entities, &entity_count,
                    *day, floor_number, resources_collected,
                    monsters_defeated, &floor_log);
                return 0;
            }
            continue;
        }

        int move_result = map_try_move(map, dx, dy);
        if (move_result == 0) continue;

        player->x = map->hero_x;
        player->y = map->hero_y;

        /* ЛР7: учёт шага и запись в лог */
        stats_add_step(&player->stats);
        const char *dir_name = "неизвестно";
        if (dy == -1) dir_name = "север";
        else if (dy == 1) dir_name = "юг";
        else if (dx == -1) dir_name = "запад";
        else if (dx == 1) dir_name = "восток";
        snprintf(log_buf, sizeof(log_buf), "Шаг на %s", dir_name);
        floorlog_event(&floor_log, log_buf);

        if (!adventure_process_step(player))
        {
            adventure_cleanup(&map, &entities, &entity_count,
                *day, floor_number, resources_collected,
                monsters_defeated, &floor_log);
            return 0;
        }

        snprintf(last_event, sizeof(last_event), "Вы переместились по этажу");

        if (move_result == 2)
        {
            if (!player_spend_stamina(player, FLOOR_STAMINA_COST))
            {
                printf("Не хватило сил на переход этажа — вы падаете!\n");
                player_take_gold_percent(player, 50);
                adventure_cleanup(&map, &entities, &entity_count,
                    *day, floor_number, resources_collected,
                    monsters_defeated, &floor_log);
                return 0;
            }

            if (!adventure_check_stamina(player))
            {
                adventure_cleanup(&map, &entities, &entity_count,
                    *day, floor_number, resources_collected,
                    monsters_defeated, &floor_log);
                return 0;
            }

            advance_time(day, hour, 1);
            int reward = GOLD_BASE_MULT * floor_number;
            player_add_gold(player, reward);
            snprintf(last_event, sizeof(last_event),
                "Этаж пройден: получено %d золота, время +1 час", reward);
            printf("Этаж пройден! Награда: %d золота, время +1 ч.\n", reward);

            if (*hour == NIGHT_HOUR)
            {
                printf("Наступило 02:00 — вы засыпаете прямо на карте!\n");
                player_take_gold_percent(player, 50);
                adventure_cleanup(&map, &entities, &entity_count,
                    *day, floor_number, resources_collected,
                    monsters_defeated, &floor_log);
                return 0;
            }

            /* ЛР7: завершаем хронометраж текущего этажа.
             * Рекорд скорости пишется ИМЕННО здесь — только при переходе. */
            double elapsed = difftime(time(NULL), floor_start);
            stats_record_floor_time(&player->stats, elapsed);
            floorlog_event(&floor_log, "Переход на следующий уровень");
            floorlog_close(&floor_log);

            floor_number++;
            entity_destroy(&entities, &entity_count);
            map_destroy(map);
            map = map_create(floor_number);
            if (!map)
            {
                entity_write_trip_diary(*day, floor_number - 1,
                    resources_collected, monsters_defeated);
                return 0;
            }

            entity_reset_floor_bonuses(player);
            entities = entity_generate(map, floor_number, &entity_count);
            if (!entities)
            {
                map_destroy(map);
                entity_write_trip_diary(*day, floor_number,
                    resources_collected, monsters_defeated);
                return 0;
            }

            player->x = map->hero_x;
            player->y = map->hero_y;

            /* ЛР7: старт хронометража нового этажа */
            stats_update_max_floor(&player->stats, floor_number);
            floor_start = time(NULL);
            floorlog_open(&floor_log, player->name, floor_number);
            snprintf(log_buf, sizeof(log_buf), "Появились на клетке (%d, %d)",
                map->hero_x, map->hero_y);
            floorlog_event(&floor_log, log_buf);

            snprintf(last_event, sizeof(last_event),
                "Вы поднялись на этаж %d", floor_number);
        }
    }
}

/* Конец изменений ЛР6 */

/* Проверяет возможность похода и запускает приключение персонажа */
void menu_adventure(Player *player, int *day, int *hour)
{
    if (!player_exists(player)) return;

    if (player->stamina <= 0)
    {
        printf("Выносливость на нуле — отправляться в поход нельзя. Отдохните.\n");
        return;
    }
    if (*hour == NIGHT_HOUR)
    {
        printf("Сейчас 02:00 ночи — фермер должен спать.\n");
        return;
    }

    printf("\nВы отправляетесь в приключение...\n");
    int result = run_adventure(player, day, hour);
    if (result == 1)
    {
        printf("Вы вернулись на ферму.\n");
    }
    else
    {
        printf("Вы очнулись дома. Приключение окончено.\n");
    }
}

/* ЛР7: сохранение персонажа в файл */
void menu_save(Player *player, int day, int hour)
{
    if (!player_exists(player)) return;

    /* ЛР7: фиксируем время текущей сессии перед сохранением */
    stats_add_play_time(&player->stats,
        difftime(time(NULL), player->session_start));
    player->session_start = time(NULL);

    if (save_game(player, day, hour, SAVE_FILE))
        printf("Персонаж сохранён в %s\n", SAVE_FILE);
    else
        printf("Ошибка: не удалось сохранить в %s\n", SAVE_FILE);
}

/* ЛР7: загрузка персонажа из файла */
void menu_load(Player **player, int *day, int *hour)
{
    if (!save_exists(SAVE_FILE))
    {
        printf("Файл сохранения %s не найден.\n", SAVE_FILE);
        return;
    }

    if (load_game(player, day, hour, SAVE_FILE))
        printf("Персонаж загружен из %s\n", SAVE_FILE);
    else
        printf("Ошибка: файл сохранения повреждён или имеет неверный формат.\n");
}

/* ЛР7: вывод статистики по запросу */
void menu_stats(const Player *player)
{
    if (!player_exists(player)) return;
    stats_print(&player->stats);
}
