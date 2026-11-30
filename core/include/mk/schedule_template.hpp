#ifndef MK_SCHEDULE_TEMPLATE_HPP
#define MK_SCHEDULE_TEMPLATE_HPP

#include "mk/model.hpp"

#include <cstdint>

namespace mk {

/*
 * Проверяет параметры шаблона графика. Бросает CalcError, если рабочее
 * время некорректно или сменный цикл пуст (для сменного типа).
 */
void validate_schedule_template(const ScheduleTemplate& schedule_template);

/*
 * Норма рабочего времени в день: время от начала до конца рабочего дня
 * минус обеденный перерыв.
 */
int32_t template_norm_minutes(const ScheduleTemplate& schedule_template);

}

#endif
