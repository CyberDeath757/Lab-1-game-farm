#include "common.h"
#include "input.h"
#include "effects.h"
#include "player.h"
#include "map.h"
#include "game.h"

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
