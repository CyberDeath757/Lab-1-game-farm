#include "player.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void buff_clear(Buff *buff)
{
    if (!buff) return;
    buff->type = STATUS_HEALTHY;
    buff->remaining_steps = 0;
}

int buff_is_active(const Buff *buff)
{
    return buff && buff->type != STATUS_HEALTHY && buff->remaining_steps > 0;
}

const char *buff_name(StatusEffect type)
{
    switch (type)
    {
    case STATUS_STRAIN:
        return "Растяжение";
    case STATUS_POISON:
        return "Отравление";
    case STATUS_ENERGIZED:
        return "Бодрость";
    case STATUS_HEALTHY:
    default:
        return "Здоров";
    }
}

void buff_print(const Buff *buff)
{
    if (!buff_is_active(buff))
    {
        printf("Состояние: %s\n", buff_name(STATUS_HEALTHY));
        return;
    }
    printf("Состояние: %s (осталось шагов: %d)\n",
        buff_name(buff->type), buff->remaining_steps);
}

int buff_try_random(Buff *buff)
{
    if (!buff) return 0;
    if (buff_is_active(buff)) return 0;
    if (rand() % PERCENT_BASE >= EFFECT_CHANCE_PERCENT) return 0;

    int roll = rand() % 3;
    switch (roll)
    {
    case 0:
        buff->type = STATUS_STRAIN;
        break;
    case 1:
        buff->type = STATUS_POISON;
        break;
    default:
        buff->type = STATUS_ENERGIZED;
        break;
    }
    buff->remaining_steps = EFFECT_DURATION_STEPS;

    printf("\n*** Вы получили состояние: %s (на %d шагов) ***\n",
        buff_name(buff->type), buff->remaining_steps);
    return 1;
}

int buff_doubles_stamina_cost(const Buff *buff)
{
    return buff_is_active(buff) && buff->type == STATUS_STRAIN;
}

int buff_makes_step_free(const Buff *buff)
{
    return buff_is_active(buff) && buff->type == STATUS_ENERGIZED;
}

int buff_damage_per_step(const Buff *buff)
{
    return (buff_is_active(buff) && buff->type == STATUS_POISON) ? POISON_DAMAGE : 0;
}

void buff_tick(Buff *buff)
{
    if (!buff_is_active(buff)) return;
    buff->remaining_steps--;
    if (buff->remaining_steps <= 0)
    {
        printf("Состояние \"%s\" закончилось.\n", buff_name(buff->type));
        buff_clear(buff);
    }
}

void player_destroy(Player *player)
{
    if (!player) return;
    printf("Память структуры по адресу %p освобождена\n", (void *)player);
    free(player);
}

int player_exists(const Player *player)
{
    if (!player)
    {
        printf("Сначала создайте персонажа (пункт меню [1])!\n");
        return 0;
    }
    return 1;
}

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

    int start[INVENTORY_SIZE] = {
        ITEM_SHOVEL, ITEM_HOE, ITEM_EMPTY, ITEM_STONE, ITEM_EMPTY,
        ITEM_SEEDS, ITEM_WATERING_CAN, ITEM_EMPTY, ITEM_WOOD, ITEM_EMPTY
    };
    memcpy(p->inventory, start, sizeof(start));

    printf("Создан персонаж \"%s\" (адрес: %p)\n", p->name, (void *)p);
    return p;
}

void player_restore_full(Player *player)
{
    if (!player) return;
    player->hp = player->max_hp;
    player->stamina = player->max_stamina;
}

void player_add_gold(Player *player, int amount)
{
    if (!player || amount <= 0) return;
    player->gold += amount;
}

void player_take_gold_percent(Player *player, int percent)
{
    if (!player || percent <= 0) return;
    int taken = player->gold * percent / 100;
    player->gold -= taken;
    printf("Списано золота: %d (осталось %d)\n", taken, player->gold);
}

void player_take_damage(Player *player, int dmg)
{
    if (!player || dmg <= 0) return;
    player->hp -= dmg;
    if (player->hp < 0) player->hp = 0;
}

int player_spend_stamina(Player *player, int amount)
{
    if (!player || amount <= 0) return 1;
    if (player->stamina < amount) return 0;
    player->stamina -= amount;
    return 1;
}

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
            i, player->inventory[i], item_name(player->inventory[i]));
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

void menu_inventory(const Player *player)
{
    if (!player_exists(player)) return;
    printf("\n===== ИНВЕНТАРЬ =====\n");
    for (int i = 0; i < INVENTORY_SIZE; i++)
    {
        printf("Слот %d: ID %d (%s)\n",
            i, player->inventory[i], item_name(player->inventory[i]));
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
    printf("В слот %d добавлен: %s\n", slot, item_name(item_id));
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
    printf("Удалён предмет: %s\n", item_name(player->inventory[slot]));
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
            item_name(favorite_id), favorite_id, max_count);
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
        if (strcmp(item_name(i), search_name) == 0)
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

    printf("Предмет \"%s\": ", item_name(search_id));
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
            i, player->inventory[i], item_name(player->inventory[i]));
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

