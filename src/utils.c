#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#include <wchar.h>
#endif

static char (*get_item_names(void))[MAX_NAME_LEN]
{
    static char names[ITEM_COUNT][MAX_NAME_LEN] = {
        "Пусто", "Дерево", "Камень", "Семена", "Лопата",
        "Грабли", "Тяпка", "Телега", "Лейка", "Корзина"
    };
    return names;
}

const char *item_name(int item_id)
{
    char (*names)[MAX_NAME_LEN] = get_item_names();
    if (item_id < 0 || item_id >= ITEM_COUNT) return names[0];
    return names[item_id];
}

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
        printf("Файл %s не найден; используются встроенные названия предметов.\n", ITEMS_FILE);
        return;
    }

    char line[MAX_ARTICLE_LEN];
    char (*names)[MAX_NAME_LEN] = get_item_names();
    int loaded = 0;
    while (fgets(line, sizeof(line), file) != NULL)
    {
        int item_id;
        char item_name[MAX_NAME_LEN];
        if (sscanf(line, "%d %63s", &item_id, item_name) == 2)
        {
            if (item_id >= 0 && item_id < ITEM_COUNT)
            {
                strncpy(names[item_id], item_name, MAX_NAME_LEN - 1);
                names[item_id][MAX_NAME_LEN - 1] = '\0';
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


void advance_time(int *day, int *hour, int hours)
{
    if (!day || !hour || hours <= 0) return;

    *hour += hours;
    while (*hour >= HOURS_PER_DAY)
    {
        *hour -= HOURS_PER_DAY;
        (*day)++;
    }
}
