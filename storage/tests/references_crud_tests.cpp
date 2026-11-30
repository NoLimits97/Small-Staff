#include "test_framework.hpp"

#include "mk/repositories.hpp"

#include <QTemporaryDir>

#include <cstdint>
#include <stdexcept>
#include <string>

namespace {

mk::Employee make_employee(
    int64_t org_id,
    int64_t department_id,
    const std::string& number,
    const std::string& name) {
    mk::Employee employee;
    employee.personnel_number = number;
    employee.full_name = name;
    employee.org_id = org_id;
    employee.department_id = department_id;
    employee.position_id = 1;
    employee.employment_kind_id = 1;
    employee.work_schedule_id = 1;
    employee.rate = mk::Money(100000);
    employee.rate_unit = mk::RateUnit::Month;
    employee.hire_date = mk::Date(2026, 1, 1);
    return employee;
}

mk::TimeFact make_time_fact(
    int64_t employee_id,
    int64_t absence_kind_id) {
    mk::TimeFact fact;
    fact.employee_id = employee_id;
    fact.date = mk::Date(2026, 1, 5);
    fact.worked_minutes = 0;
    fact.absence_kind_id = absence_kind_id;
    return fact;
}

}

TEST(storage_department_crud_round_trip) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("departments.sqlite"));

    const int64_t id = mk::create_department(
        database, {0, 1, "Цех"});
    REQUIRE(id > 0);

    const auto saved = mk::read_department(database, id);
    REQUIRE(saved.has_value());
    REQUIRE_EQUAL(saved->id, id);
    REQUIRE_EQUAL(saved->org_id, int64_t{1});
    REQUIRE_EQUAL(saved->name, std::string("Цех"));

    mk::Department changed = *saved;
    changed.name = "Цех №2";
    mk::update_department(database, changed);

    const auto updated = mk::read_department(database, id);
    REQUIRE(updated.has_value());
    REQUIRE_EQUAL(updated->name, std::string("Цех №2"));

    mk::delete_department(database, id);
    REQUIRE(!mk::read_department(database, id).has_value());
}

TEST(storage_department_requires_name) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("departments.sqlite"));

    REQUIRE_THROWS(mk::create_department(database, {0, 1, ""}));

    const int64_t id =
        mk::create_department(database, {0, 1, "Цех"});
    mk::Department changed = *mk::read_department(database, id);
    changed.name = "";
    REQUIRE_THROWS(mk::update_department(database, changed));
}

TEST(storage_department_delete_in_use_fails) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("departments.sqlite"));

    const int64_t department_id =
        mk::create_department(database, {0, 1, "Цех"});
    (void)mk::create_employee(
        database,
        make_employee(1, department_id, "001", "Сотрудник"));

    REQUIRE_THROWS(mk::delete_department(database, department_id));
    REQUIRE(mk::read_department(database, department_id).has_value());
}

TEST(storage_department_update_missing_fails) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("departments.sqlite"));

    REQUIRE_THROWS(
        mk::update_department(database, {999, 1, "Нет такого"}));
    REQUIRE_THROWS(mk::delete_department(database, 999));
}

TEST(storage_employment_kind_crud_round_trip) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("kinds.sqlite"));

    const int64_t id = mk::create_employment_kind(
        database, {0, "part_time", "Совместительство"});
    REQUIRE(id > 0);

    const auto saved = mk::read_employment_kind(database, id);
    REQUIRE(saved.has_value());
    REQUIRE_EQUAL(saved->code, std::string("part_time"));
    REQUIRE_EQUAL(saved->name, std::string("Совместительство"));

    mk::EmploymentKind changed = *saved;
    changed.code = "contract";
    changed.name = "Договор подряда";
    mk::update_employment_kind(database, changed);

    const auto updated = mk::read_employment_kind(database, id);
    REQUIRE(updated.has_value());
    REQUIRE_EQUAL(updated->code, std::string("contract"));
    REQUIRE_EQUAL(updated->name, std::string("Договор подряда"));

    mk::delete_employment_kind(database, id);
    REQUIRE(!mk::read_employment_kind(database, id).has_value());
}

TEST(storage_employment_kind_validates_code_and_name) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("kinds.sqlite"));

    REQUIRE_THROWS(
        mk::create_employment_kind(database, {0, "", "Без кода"}));
    REQUIRE_THROWS(
        mk::create_employment_kind(database, {0, "code", ""}));
}

TEST(storage_reference_codes_are_unique) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("kinds.sqlite"));

    (void)mk::create_employment_kind(
        database, {0, "shift", "Сменный график"});
    REQUIRE_THROWS(
        mk::create_employment_kind(database, {0, "shift", "Дубликат"}));

    (void)mk::create_absence_kind(
        database, {0, "trip", "Командировка", true});
    REQUIRE_THROWS(
        mk::create_absence_kind(database, {0, "trip", "Дубликат", false}));
}

TEST(storage_employment_kind_delete_in_use_fails) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("kinds.sqlite"));

    const int64_t department_id =
        mk::create_department(database, {0, 1, "Цех"});
    mk::Employee employee =
        make_employee(1, department_id, "001", "Сотрудник");
    employee.employment_kind_id = 1;
    const int64_t employee_id =
        mk::create_employee(database, employee);
    (void)employee_id;

    REQUIRE_THROWS(mk::delete_employment_kind(database, 1));
    REQUIRE(mk::read_employment_kind(database, 1).has_value());
}

TEST(storage_absence_kind_crud_round_trip) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("absence.sqlite"));

    const int64_t id = mk::create_absence_kind(
        database, {0, "study", "Учебный отпуск", true});
    REQUIRE(id > 0);

    const auto saved = mk::read_absence_kind(database, id);
    REQUIRE(saved.has_value());
    REQUIRE_EQUAL(saved->code, std::string("study"));
    REQUIRE_EQUAL(saved->name, std::string("Учебный отпуск"));
    REQUIRE(saved->paid);

    mk::AbsenceKind changed = *saved;
    changed.name = "Учебный отпуск (без оплаты)";
    changed.paid = false;
    mk::update_absence_kind(database, changed);

    const auto updated = mk::read_absence_kind(database, id);
    REQUIRE(updated.has_value());
    REQUIRE_EQUAL(
        updated->name, std::string("Учебный отпуск (без оплаты)"));
    REQUIRE(!updated->paid);

    mk::delete_absence_kind(database, id);
    REQUIRE(!mk::read_absence_kind(database, id).has_value());
}

TEST(storage_absence_kind_validates_code_and_name) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("absence.sqlite"));

    REQUIRE_THROWS(
        mk::create_absence_kind(database, {0, "", "Без кода", false}));
    REQUIRE_THROWS(
        mk::create_absence_kind(database, {0, "code", "", false}));
}

TEST(storage_absence_kind_delete_in_use_fails) {
    QTemporaryDir directory;
    REQUIRE(directory.isValid());
    mk::Database database;
    database.create_new(directory.filePath("absence.sqlite"));

    const int64_t department_id =
        mk::create_department(database, {0, 1, "Цех"});
    const int64_t employee_id = mk::create_employee(
        database,
        make_employee(1, department_id, "001", "Сотрудник"));

    (void)mk::create_time_fact(
        database, make_time_fact(employee_id, 1));

    REQUIRE_THROWS(mk::delete_absence_kind(database, 1));
    REQUIRE(mk::read_absence_kind(database, 1).has_value());
}
