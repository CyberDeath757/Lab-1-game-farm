#ifndef EFFECTS_H
#define EFFECTS_H
#include "common.h"

/* Состояния и травмы */
void buff_clear(Buff *buff);
int buff_is_active(const Buff *buff);
const char *buff_name(StatusEffect type);
void buff_print(const Buff *buff);
int buff_try_random(Buff *buff);
int buff_doubles_stamina_cost(const Buff *buff);
int buff_makes_step_free(const Buff *buff);
int buff_damage_per_step(const Buff *buff);
void buff_tick(Buff *buff);

#endif
