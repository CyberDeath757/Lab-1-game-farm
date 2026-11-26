#include "common.h"
#include "input.h"
#include "effects.h"
#include "player.h"
#include "map.h"
void advance_time(int *day, int *hour, int hours)
{
    *hour += hours;
    while (*hour >= 24)
    {
        *hour -= 24;
        (*day)++;
    }
}

int hours_until_night(int hour)
{
    if (hour >= NIGHT_HOUR) return 24 - hour + NIGHT_HOUR;
    return NIGHT_HOUR - hour;
}

/* Главное меню и подменю */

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
    printf("Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        printf("  Слот %d: ID %d (%s)\n",
            i, player->inventory[i], item_names[player->inventory[i]]);
    }
}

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

void menu_inventory(const Player *player)
{
    if (!player_exists(player)) return;
    printf("\n===== ИНВЕНТАРЬ =====\n");
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        printf("Слот %d: ID %d (%s)\n",
            i, player->inventory[i], item_names[player->inventory[i]]);
    }
}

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
    printf("В слот %d добавлен: %s\n", slot, item_names[item_id]);
}

void menu_drop_slot(Player *player)
{
    if (!player_exists(player)) return;

    int slot;
    if (!read_number_in_range("Номер слота (0..9): ", &slot, 0, INVENTORY_SIZE - 1))
    {
        printf("Ошибка: слот должен быть 0..9.\n");
        return;
    }
    printf("Удалён предмет: %s\n", item_names[player->inventory[slot]]);
    player->inventory[slot] = 0;
}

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
            item_names[favorite_id], favorite_id, max_count);
    }
}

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
        if (strcmp(item_names[i], search_name) == 0)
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

    printf("Предмет \"%s\": ", item_names[search_id]);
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

void write_diary(const Player *player, int day, int hour)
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
            i, player->inventory[i], item_names[player->inventory[i]]);
    }
    fprintf(file, "\n");
    fclose(file);
    printf("Состояние записано в %s\n", DIARY_FILE);
}

void menu_diary(const Player *player, int day, int hour)
{
    if (!player_exists(player)) return;
    write_diary(player, day, hour);
}

int contains_word_ci(const char *line, const char *word)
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

void wrap_word_in_brackets(const char *src, const char *word,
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

void process_encyclopedia(const char *search_word)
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

void map_render(const Map *map, const Player *player, int day, int hour)
{
    if (!map) return;

    printf("\n===== ЭТАЖ %d =====\n", map->floor_number);
    printf("HP: %d/%d | Выносливость: %d/%d | Золото: %d | Этаж: %d | Время: День %d, %02d:00\n",
        player->hp, player->max_hp,
        player->stamina, player->max_stamina,
        player->gold, map->floor_number, day, hour);
    buff_print(&player->buff);
    printf("W/A/S/D — шаг, Q — выход (только на U), ^ — руна-телепорт\n\n");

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

int ask_direction(int *dx, int *dy)
{
    char input[MAX_INPUT_LEN];
    printf("Направление (W/A/S/D, Q — выход): ");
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
int run_adventure(Player *player, int *day, int *hour)
{
    int floor_number = 1;
    Map *map = map_create(floor_number);
    if (!map) return 0;
    player->x = map->hero_x;
    player->y = map->hero_y;

    while (1)
    {
        map_render(map, player, *day, *hour);

        int dx, dy;
        int dir = ask_direction(&dx, &dy);

        if (dir == 0)
        {
            if (map_hero_on_exit(map))
            {
                printf("Вы вышли из приключения штатно, золото при вас.\n");
                map_destroy(map);
                return 1;
            }
            printf("Выход возможен только на лестнице U.\n");
            continue;
        }
        if (dir < 0) continue;

        int move_result = map_try_move(map, dx, dy);
        if (move_result == 0) continue;
        player->x = map->hero_x;
        player->y = map->hero_y;

        int stamina_cost = STEP_STAMINA_COST;
        if (buff_doubles_stamina_cost(&player->buff)) stamina_cost *= 2;
        if (buff_makes_step_free(&player->buff)) stamina_cost = 0;

        if (stamina_cost > 0 && !player_spend_stamina(player, stamina_cost))
        {
            printf("Выносливость на нуле — вы падаете без сил!\n");
            player_take_gold_percent(player, 50);
            map_destroy(map);
            return 0;
        }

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
            map_destroy(map);
            return 0;
        }

        if (move_result == 2)
        {
            int floor_cost = FLOOR_STAMINA_COST;
            if (buff_makes_step_free(&player->buff)) floor_cost = 0;

            if (floor_cost > 0 && !player_spend_stamina(player, floor_cost))
            {
                printf("Не хватило сил на переход этажа — вы падаете!\n");
                player_take_gold_percent(player, 50);
                map_destroy(map);
                return 0;
            }

            advance_time(day, hour, 1);
            int reward = GOLD_BASE_MULT * floor_number;
            player_add_gold(player, reward);
            printf("Этаж пройден! Награда: %d золота, время +1 ч.\n", reward);

            if (*hour == NIGHT_HOUR)
            {
                printf("Наступило 02:00 — вы засыпаете прямо на карте!\n");
                player_take_gold_percent(player, 50);
                map_destroy(map);
                return 0;
            }

            floor_number++;
            map_destroy(map);
            map = map_create(floor_number);
            if (!map) return 0;
            player->x = map->hero_x;
            player->y = map->hero_y;
        }
    }
}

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

/* main */

void print_main_menu(void)
{
    printf("\n===== ФЕРМА =====\n");
    printf("0  - Выход\n");
    printf("1  - Создать / пересоздать персонажа\n");
    printf("2  - Карточка персонажа\n");
    printf("3  - Время (часы / ждать / спать)\n");
    printf("4  - Инвентарь\n");
    printf("5  - Положить предмет\n");
    printf("6  - Выбросить предмет из слота\n");
    printf("7  - Любимый ресурс\n");
    printf("8  - Поиск предмета по названию\n");
    printf("9  - Записать состояние в дневник\n");
    printf("10 - Расшифровать старые записи (Энциклопедия)\n");
    printf("11 - Выбросить предмет по ID\n");
    printf("12 - Отправиться в приключение\n");
}

