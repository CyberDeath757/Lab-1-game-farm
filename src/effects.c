#include "entity.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "effects.h"


/* Сбрасывает эффект и возвращает персонажа в обычное состояние */
void buff_clear(Buff *buff)
{
    if (!buff) return;
    buff->type = STATUS_HEALTHY;
    buff->remaining_steps = 0;
}

/* Проверяет, действует ли сейчас эффект состояния */
int buff_is_active(const Buff *buff)
{
    return buff && buff->type != STATUS_HEALTHY && buff->remaining_steps > 0;
}

/* Название эффекта по его типу */
static const char *buff_name(StatusEffect type)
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

/* Выводит текущее состояние персонажа и оставшееся время эффекта */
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
    if (rand() % 100 >= EFFECT_CHANCE_PERCENT) return 0;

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

/* Проверяет, увеличивает ли активный эффект расход выносливости вдвое */
int buff_doubles_stamina_cost(const Buff *buff)
{
    return buff_is_active(buff) && buff->type == STATUS_STRAIN;
}

/* Проверяет, делает ли действующий эффект следующий шаг бесплатным */
int buff_makes_step_free(const Buff *buff)
{
    return buff_is_active(buff) && buff->type == STATUS_ENERGIZED;
}

/* Возвращает количество урона, наносимого эффектом за один шаг */
int buff_damage_per_step(const Buff *buff)
{
    return (buff_is_active(buff) && buff->type == STATUS_POISON) ? 2 : 0;
}

/* Уменьшает длительность эффекта и сбрасывает его после завершения */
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

