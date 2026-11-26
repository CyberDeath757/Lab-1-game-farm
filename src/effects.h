#ifndef EFFECTS_H
#define EFFECTS_H

/* Эффекты (вариант) */
/* ВАРИАНТ 3: "Система состояний и травм" */

#define EFFECT_DURATION_STEPS 10
#define EFFECT_CHANCE_PERCENT 5

typedef enum {
    STATUS_HEALTHY = 0,
    STATUS_STRAIN = 1,
    STATUS_POISON = 2,
    STATUS_ENERGIZED = 3
} StatusEffect;

typedef struct {
    StatusEffect type;
    int remaining_steps;
} Buff;

/* Состояния и травмы */
void buff_clear(Buff *buff);
int buff_is_active(const Buff *buff);
void buff_print(const Buff *buff);
int buff_try_random(Buff *buff);
int buff_doubles_stamina_cost(const Buff *buff);
int buff_makes_step_free(const Buff *buff);
int buff_damage_per_step(const Buff *buff);
void buff_tick(Buff *buff);

#endif
