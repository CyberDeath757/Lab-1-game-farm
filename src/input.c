#include "common.h"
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

int read_number_in_range(const char *prompt, int *number, int min, int max)
{
    int value;
    if (!read_number(prompt, &value)) return 0;
    if (value < min || value > max) return 0;
    *number = value;
    return 1;
}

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
                strncpy(item_names[item_id], item_name, MAX_NAME_LEN - 1);
                item_names[item_id][MAX_NAME_LEN - 1] = '\0';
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

