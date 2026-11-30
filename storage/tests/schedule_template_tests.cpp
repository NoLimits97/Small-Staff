#include "test_framework.hpp"

#include "mk/repositories.hpp"
#include "mk/schedule_template.hpp"

#include <QSqlError>
#include <QSqlQuery>
#include <QTemporaryDir>

#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void exec_sql(mk::Database& database, const QString& sql) {
    QSqlQuery query(database.sql());
    if (!query.exec(sql)) {
        throw std::runtime_error(query.lastError().text().toStdString());
    }
}

mk::ScheduleTemplate make_template() {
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

TEST(storage_schedule_template_crud_round_trip) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("templates.sqlite"));

    const int64_t id =
        mk::create_schedule_template(database, make_template());
    REQUIRE(id > 0);

    const auto saved = mk::read_schedule_template(database, id);
    REQUIRE(saved.has_value());
    REQUIRE_EQUAL(saved->name, std::string("Сменный 2/2, 12:00"));
    REQUIRE(saved->kind == mk::ScheduleKind::Shift);
    REQUIRE_EQUAL(saved->start_minutes, int32_t{480});
    REQUIRE_EQUAL(saved->end_minutes, int32_t{1260});
    REQUIRE_EQUAL(saved->break_minutes, int32_t{60});
    REQUIRE_EQUAL(saved->shift_cycle, std::string("WWRR"));
    REQUIRE_EQUAL(mk::template_norm_minutes(*saved), int32_t{720});

    mk::ScheduleTemplate changed = *saved;
    changed.name = "Сменный 2/2, 11:00";
    changed.end_minutes = 20 * 60;
    mk::update_schedule_template(database, changed);

    const auto updated = mk::read_schedule_template(database, id);
    REQUIRE(updated.has_value());
    REQUIRE_EQUAL(updated->name, std::string("Сменный 2/2, 11:00"));
    REQUIRE_EQUAL(mk::template_norm_minutes(*updated), int32_t{660});

    const std::vector<mk::ScheduleTemplate> all =
        mk::list_schedule_templates(database);
    bool found = false;
    for (const mk::ScheduleTemplate& value : all) {
        if (value.id == id) {
            found = true;
        }
    }
    REQUIRE(found);

    mk::delete_schedule_template(database, id);
    REQUIRE(!mk::read_schedule_template(database, id).has_value());
}

TEST(storage_schedule_template_rejects_empty_name) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("templates.sqlite"));

    mk::ScheduleTemplate value = make_template();
    value.name.clear();
    REQUIRE_THROWS(mk::create_schedule_template(database, value));
}

TEST(storage_schedule_template_rejects_invalid_day) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("templates.sqlite"));

    mk::ScheduleTemplate value = make_template();
    value.end_minutes = value.start_minutes;
    REQUIRE_THROWS(mk::create_schedule_template(database, value));

    mk::ScheduleTemplate shift = make_template();
    shift.shift_cycle.clear();
    REQUIRE_THROWS(mk::create_schedule_template(database, shift));
}

TEST(storage_schedule_template_update_and_delete_missing_fails) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("templates.sqlite"));

    mk::ScheduleTemplate value = make_template();
    value.id = 999;
    REQUIRE_THROWS(mk::update_schedule_template(database, value));
    REQUIRE_THROWS(mk::delete_schedule_template(database, 999));
}

TEST(storage_schedule_templates_seeded_on_new_database) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("templates.sqlite"));

    const std::vector<mk::ScheduleTemplate> all =
        mk::list_schedule_templates(database);
    REQUIRE(all.size() >= std::size_t{4});

    bool has_five_day = false;
    bool has_shift = false;
    for (const mk::ScheduleTemplate& value : all) {
        if (value.kind == mk::ScheduleKind::FiveDay) {
            has_five_day = mk::template_norm_minutes(value) > 0;
        }
        if (value.kind == mk::ScheduleKind::Shift) {
            has_shift = !value.shift_cycle.empty();
        }
    }
    REQUIRE(has_five_day);
    REQUIRE(has_shift);
}

TEST(storage_schedule_template_table_created_for_legacy_database) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("legacy.sqlite"));

    exec_sql(database, QStringLiteral("DROP TABLE ScheduleTemplate"));

    const std::vector<mk::ScheduleTemplate> all =
        mk::list_schedule_templates(database);
    REQUIRE(all.empty());

    const int64_t id =
        mk::create_schedule_template(database, make_template());
    REQUIRE(id > 0);
    REQUIRE(mk::read_schedule_template(database, id).has_value());
}
