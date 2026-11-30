#include "mk/schedule_template.hpp"

namespace mk {

void validate_schedule_template(
    const ScheduleTemplate& schedule_template) {
    if (schedule_template.start_minutes < 0 ||
        schedule_template.start_minutes >= 24 * 60) {
        throw CalcError("work day start must be within a day");
    }

    if (schedule_template.end_minutes <= schedule_template.start_minutes ||
        schedule_template.end_minutes > 24 * 60) {
        throw CalcError("work day end must be after start");
    }

    if (schedule_template.break_minutes < 0) {
        throw CalcError("break minutes must not be negative");
    }

    const int32_t duration =
        schedule_template.end_minutes - schedule_template.start_minutes;
    if (schedule_template.break_minutes >= duration) {
        throw CalcError("break must be shorter than the work day");
    }

    if (schedule_template.kind == ScheduleKind::FiveDay) {
        return;
    }

    if (schedule_template.kind != ScheduleKind::Shift) {
        throw CalcError("invalid schedule kind");
    }

    if (schedule_template.shift_cycle.empty()) {
        throw CalcError("shift cycle must not be empty");
    }

    for (const char character : schedule_template.shift_cycle) {
        if (character != 'W' && character != 'R') {
            throw CalcError("shift cycle must contain only W and R");
        }
    }
}

int32_t template_norm_minutes(
    const ScheduleTemplate& schedule_template) {
    validate_schedule_template(schedule_template);
    return schedule_template.end_minutes -
        schedule_template.start_minutes -
        schedule_template.break_minutes;
}

}
