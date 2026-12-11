#include "utils.h"
#include "effects.h"
#include "entity.h"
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
    printf("Координаты: (%d, %d)\n", player->x, player->y);
    printf("Игровое время: День %d, %02d:00\n", day, hour);
    printf("Реальное время: %s\n", timebuf);
    buff_print(&player->buff);
    /* ===== НАЧАЛО КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */
    printf("Атака: %d | Защита: %d\n", player->attack, player->defense);
    /* ===== КОНЕЦ КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */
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
static void map_render(const Map *map, const Player *player, int day, int hour, const char *event_message)
{
    if (!map) return;

    printf("\n===== ЭТАЖ %d =====\n", map->floor_number);
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: День %d, %02d:00\n",
        player->hp, player->max_hp,
        player->stamina, player->max_stamina,
        player->gold, map->floor_number, day, hour);
    buff_print(&player->buff);
    /* ===== НАЧАЛО КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */
    printf("Атака: %d | Защита: %d\n", player->attack, player->defense);
    /* ===== КОНЕЦ КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */
    printf("W/A/S/D — шаг, Q — домой (только на D), ^ — руна-телепорт\n\n");

    for (int y = 0; y < map->height; y++)
    {
        for (int x = 0; x < map->width; x++)
        {
            if (map->runes[y][x] && map->grid[y][x] != HERO_CHAR)
                putchar(RUNE_CHAR);
            else
                putchar(map->grid[y][x]);
        }
        putchar('\n');
    }
    putchar('\n');
}

/* Считывает направление движения героя и преобраз
    /* ===== НАЧАЛО КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */
    printf("Последнее событие: %s\n", event_message);
    /* ===== КОНЕЦ КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */
ует его в координатный шаг */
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

/* Возвращает: 1 — штатный выход, 0 — эвакуация */
/* Запускает игровой цикл приключения и обрабатывает перемещение, эффекты и переходы */
/* ===== НАЧАЛО КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */
/* Записывает краткий отчёт о завершённом походе в дневник */
static void adventure_write_report(int day, int floor_number, int resources, int monsters)
{
    FILE *file = fopen(DIARY_FILE, "a");
    if (!file)
    {
        printf("Ошибка: не удалось записать отчёт в %s\n", DIARY_FILE);
        return;
    }
    fprintf(file, "===== Отчёт о походе =====\nДень: %d | Этаж: %d\nРесурсов добыто: %d | Монстров побеждено: %d\n\n",
        day, floor_number, resources, monsters);
    fclose(file);
}

/* Запускает игровой цикл приключения с отдельными фазами ввода, обновления и отрисовки */
static int run_adventure(Player *player, int *day, int *hour)
{
    int floor_number = 1, resources = 0, monsters = 0;
    char event_message[MAX_INPUT_LEN] = "Поход начался";
    Map *map = map_create(floor_number);
    Entity *entities = NULL;
    int count = 0;
    if (!map) return 0;
    if (!entity_generate(map, floor_number, &entities, &count))
    {
        map_destroy(map);
        return 0;
    }
    player->x = map->hero_x;
    player->y = map->hero_y;

    while (1)
    {
        map_render(map, player, *day, *hour, event_message);
        int dx, dy;
        int dir = ask_direction(&dx, &dy);

        if (dir == 0)
        {
            if (!map_hero_on_exit(map))
            {
                printf("Домой можно вернуться только с лестницы D.\n");
                continue;
            }
            entity_destroy(&entities, &count);
            map_destroy(map);
            entity_reset_floor_effects(player);
            adventure_write_report(*day, floor_number, resources, monsters);
            printf("Вы вышли из приключения штатно, золото при вас.\n");
            return 1;
        }
        if (dir < 0) continue;

        /* UPDATE: проверяем сущность на целевой клетке до обычного перемещения */
        int tx = map->hero_x + dx, ty = map->hero_y + dy;
        int index = entity_find(entities, count, tx, ty);
        if (index >= 0)
        {
            if (!player_spend_stamina(player, 2))
            {
                snprintf(event_message, sizeof(event_message), "Не хватает выносливости");
                goto evacuation;
            }
            int alive = entity_interact(player, map, &entities[index],
                floor_number, event_message, sizeof(event_message), &resources, &monsters);
            player->x = map->hero_x;
            player->y = map->hero_y;
            if (!alive || player->hp <= 0 || player->stamina <= 0)
                goto evacuation;
            int poison = buff_damage_per_step(&player->buff);
            if (poison) player_take_damage(player, poison);
            buff_tick(&player->buff);
            if (player->hp <= 0) goto evacuation;
            continue;
        }

        /* Обычное перемещение сохраняет правила предыдущей лабораторной */
        int move_result = map_try_move(map, dx, dy);
        if (!move_result) continue;
        player->x = map->hero_x;
        player->y = map->hero_y;
        int cost = STEP_STAMINA_COST;
        if (buff_doubles_stamina_cost(&player->buff)) cost *= 2;
        if (buff_makes_step_free(&player->buff)) cost = 0;
        if (cost && !player_spend_stamina(player, cost)) goto evacuation;
        if (cost && player->stamina <= 0) goto evacuation;

        int damage = buff_damage_per_step(&player->buff);
        if (damage)
        {
            player_take_damage(player, damage);
            snprintf(event_message, sizeof(event_message), "Отравление: -%d HP", damage);
        }
        else snprintf(event_message, sizeof(event_message), "Вы сделали шаг");
        buff_tick(&player->buff);
        buff_try_random(&player->buff);
        if (player->hp <= 0) goto evacuation;

        if (move_result == 2)
        {
            if (!player_spend_stamina(player, FLOOR_STAMINA_COST) || player->stamina <= 0)
                goto evacuation;
            advance_time(day, hour, 1);
            player_add_gold(player, GOLD_BASE_MULT * floor_number);
            if (*hour == NIGHT_HOUR) goto evacuation;

            entity_destroy(&entities, &count);
            map_destroy(map);
            floor_number++;
            entity_reset_floor_effects(player);
            map = map_create(floor_number);
            if (!map) return 0;
            if (!entity_generate(map, floor_number, &entities, &count))
            {
                map_destroy(map);
                return 0;
            }
            player->x = map->hero_x;
            player->y = map->hero_y;
        }
    }

evacuation:
    printf("Приключение завершено: обморок или нехватка выносливости.\n");
    player_take_gold_percent(player, 50);
    entity_destroy(&entities, &count);
    map_destroy(map);
    entity_reset_floor_effects(player);
    adventure_write_report(*day, floor_number, resources, monsters);
    return 0;
}
/* ===== КОНЕЦ КОДА ЛАБОРАТОРНОЙ РАБОТЫ № 6 ===== */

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
