#include "test_framework.hpp"

#include "mk/schedule_template.hpp"

#include <cstdint>
#include <string>

namespace {

mk::ScheduleTemplate five_day_template() {
    mk::ScheduleTemplate value;
    value.name = "Пятидневка 5/2, 8:00";
    value.kind = mk::ScheduleKind::FiveDay;
    value.start_minutes = 9 * 60;
    value.end_minutes = 18 * 60;
    value.break_minutes = 60;
    return value;
}

mk::ScheduleTemplate shift_template() {
    mk::ScheduleTemplate value;
    value.name = "Сменный 2/2, 12:00";
    value.kind = mk::ScheduleKind::Shift;
    value.start_minutes = 8 * 60;
    value.end_minutes = 21 * 60;
    value.break_minutes = 60;
    value.shift_cycle = "WWRR";
    return value;
}

}

TEST(schedule_template_norm_subtracts_break) {
    REQUIRE_EQUAL(
        mk::template_norm_minutes(five_day_template()), int32_t{480});
}

TEST(schedule_template_norm_without_break) {
    mk::ScheduleTemplate value = five_day_template();
    value.break_minutes = 0;
    REQUIRE_EQUAL(
        mk::template_norm_minutes(value), int32_t{540});
}

TEST(schedule_template_norm_for_shift) {
    REQUIRE_EQUAL(
        mk::template_norm_minutes(shift_template()), int32_t{720});
}

TEST(schedule_template_allows_full_day) {
    mk::ScheduleTemplate value = five_day_template();
    value.start_minutes = 0;
    value.end_minutes = 24 * 60;
    value.break_minutes = 0;
    REQUIRE_EQUAL(
        mk::template_norm_minutes(value), int32_t{1440});
}

TEST(schedule_template_rejects_end_not_after_start) {
    mk::ScheduleTemplate value = five_day_template();
    value.end_minutes = value.start_minutes;
    REQUIRE_THROWS(mk::validate_schedule_template(value));

    value.end_minutes = value.start_minutes - 60;
    REQUIRE_THROWS(mk::validate_schedule_template(value));
}

TEST(schedule_template_rejects_start_out_of_day) {
    mk::ScheduleTemplate value = five_day_template();
    value.start_minutes = -1;
    REQUIRE_THROWS(mk::validate_schedule_template(value));

    value.start_minutes = 24 * 60;
    REQUIRE_THROWS(mk::validate_schedule_template(value));
}

TEST(schedule_template_rejects_end_after_midnight) {
    mk::ScheduleTemplate value = five_day_template();
    value.end_minutes = 24 * 60 + 1;
    REQUIRE_THROWS(mk::validate_schedule_template(value));
}

TEST(schedule_template_rejects_negative_break) {
    mk::ScheduleTemplate value = five_day_template();
    value.break_minutes = -1;
    REQUIRE_THROWS(mk::validate_schedule_template(value));
}

TEST(schedule_template_rejects_break_longer_than_day) {
    mk::ScheduleTemplate value = five_day_template();
    value.break_minutes = 9 * 60;
    REQUIRE_THROWS(mk::validate_schedule_template(value));

    value.break_minutes = 9 * 60 - 1;
    REQUIRE_EQUAL(
        mk::template_norm_minutes(value), int32_t{1});
}

TEST(schedule_template_shift_requires_cycle) {
    mk::ScheduleTemplate value = shift_template();
    value.shift_cycle.clear();
    REQUIRE_THROWS(mk::validate_schedule_template(value));
}

TEST(schedule_template_shift_rejects_unknown_cycle_letters) {
    mk::ScheduleTemplate value = shift_template();
    value.shift_cycle = "WWX";
    REQUIRE_THROWS(mk::validate_schedule_template(value));

    value.shift_cycle = "wwrr";
    REQUIRE_THROWS(mk::validate_schedule_template(value));
}

TEST(schedule_template_rejects_unknown_kind) {
    mk::ScheduleTemplate value = five_day_template();
    value.kind = static_cast<mk::ScheduleKind>(99);
    REQUIRE_THROWS(mk::validate_schedule_template(value));
}

TEST(schedule_template_five_day_ignores_cycle) {
    mk::ScheduleTemplate value = five_day_template();
    value.shift_cycle = "WWRR";
    REQUIRE_EQUAL(
        mk::template_norm_minutes(value), int32_t{480});
}
