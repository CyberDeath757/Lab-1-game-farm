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

/* Помск предмета по названию и возвращение его ID. */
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

    /* Начало изменений ЛР6 */
    /* ЛР6: задаём начальную силу удара и защиту */
    p->attack = BASE_ATTACK;
    p->defense = BASE_DEFENSE;
    p->floor_attack_bonus = 0;
    p->floor_defense_bonus = 0;
    /* Конец изменений ЛР6 */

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
