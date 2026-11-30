#ifndef MK_GUI_DIALOGS_HPP
#define MK_GUI_DIALOGS_HPP

#include "mk/database.hpp"
#include "mk/model.hpp"

#include <cstdint>
#include <functional>
#include <vector>

class QWidget;

namespace mk::gui {

bool create_employee_dialog(
    QWidget* parent,
    Database& database,
    int64_t org_id,
    int64_t& created_id);

void employee_card_dialog(
    QWidget* parent,
    Database& database,
    int64_t org_id,
    int64_t employee_id,
    const std::function<void()>& refresh_list);

bool edit_position_dialog(QWidget* parent, Position& position);
bool edit_work_schedule_dialog(
    QWidget* parent,
    WorkSchedule& schedule,
    const std::vector<ScheduleTemplate>& templates);
bool edit_department_dialog(QWidget* parent, Department& department);
bool edit_employment_kind_dialog(
    QWidget* parent,
    EmploymentKind& kind);
bool edit_absence_kind_dialog(QWidget* parent, AbsenceKind& kind);
bool edit_schedule_template_dialog(
    QWidget* parent,
    ScheduleTemplate& value);

}

#endif
