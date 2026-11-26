#include "game.h"

#include <stdio.h>
#include <ctype.h>

static int hours_until_night(int hour)
{
    if (hour >= NIGHT_HOUR) return 24 - hour + NIGHT_HOUR;
    return NIGHT_HOUR - hour;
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

static void map_render(const Map *map, const Player *player, int day, int hour)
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

static int ask_direction(int *dx, int *dy)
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

static int run_adventure(Player *player, int *day, int *hour)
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

