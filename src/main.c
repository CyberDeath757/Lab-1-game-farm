#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#endif

/* main */

static void print_main_menu(void)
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
/* Настройка консоли, загрузка предметов и запуск главног цикла меню */
int main(void)
{
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleTitleW(L"Ферма");
#endif

    srand((unsigned)time(NULL));

    int current_day = 1;
    int current_hour = START_HOUR;
    Player *player = NULL;

    load_items();

    while (1)
    {
        int choice;
        print_main_menu();

        if (!read_number("Выберите действие: ", &choice))
        {
            printf("Ошибка: нужно ввести число.\n");
            continue;
        }

        switch (choice)
        {
        case MENU_EXIT:
            player_destroy(player);
            printf("До свидания!\\n");
            return 0;

        case MENU_CREATE:
            menu_create(&player);
            break;
        case MENU_CARD:
            player_print_card(player, current_day, current_hour);
            break;
        case MENU_TIME:
            menu_time(&current_day, &current_hour, player);
            break;
        case MENU_INVENTORY:
            menu_inventory(player);
            break;
        case MENU_PUT_ITEM:
            menu_put_item(player);
            break;
        case MENU_DROP_SLOT:
            menu_drop_slot(player);
            break;
        case MENU_FAVORITE:
            menu_favorite(player);
            break;
        case MENU_FIND_ITEM:
            menu_find_item(player);
            break;
        case MENU_DIARY:
            menu_diary(player, current_day, current_hour);
            break;
        case MENU_ENCYCLOPEDIA:
            menu_encyclopedia();
            break;
        case MENU_DROP_ID:
            menu_drop_id(player);
            break;
        case MENU_ADVENTURE:
            menu_adventure(player, &current_day, &current_hour);
            break;

        default:
            printf("Ошибка: такого пункта меню нет.\n");
        }
    }
}
