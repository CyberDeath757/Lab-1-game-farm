#include "common.h"
#include "input.h"
#include "effects.h"
/* Общие данные */
char item_names[ITEM_COUNT][MAX_NAME_LEN] = {
    "Пусто", "Дерево", "Камень", "Семена", "Лопата",
    "Грабли", "Тяпка", "Телега", "Лейка", "Корзина"
};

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

    int start[INVENTORY_SIZE] = { 4, 6, 0, 2, 0, 3, 8, 0, 1, 0 };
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

/* Карта: структура и управление памятью */
