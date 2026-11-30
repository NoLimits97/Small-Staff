#ifndef MK_GUI_UI_HELPERS_HPP
#define MK_GUI_UI_HELPERS_HPP

#include "mk/model.hpp"

#include <QDate>
#include <QString>
#include <QStringList>
#include <QTime>

#include <cstdint>
#include <optional>
#include <vector>

class QDateEdit;
class QTableWidget;
class QVBoxLayout;
class QWidget;

namespace mk::gui {

QDateEdit* create_date_edit(QWidget* parent);
Date date_from_qdate(const QDate& value);

QString department_name_or_placeholder(
    const std::vector<Department>& departments,
    int64_t id);
QString position_name_or_placeholder(
    const std::vector<Position>& positions,
    int64_t id);
QString employment_kind_name_or_placeholder(
    const std::vector<EmploymentKind>& kinds,
    int64_t id);
QString work_schedule_name_or_placeholder(
    const std::vector<WorkSchedule>& schedules,
    int64_t id);
QString preset_name_or_placeholder(
    const std::vector<PayrollPreset>& presets,
    const std::optional<int64_t>& id);

QString format_clock(int32_t minutes);
int32_t clock_minutes(const QTime& time);
QTime time_from_minutes(int32_t minutes);

void setup_table(QTableWidget* table, const QStringList& headers);
void setup_columns(
    QTableWidget* table,
    int stretch_column,
    bool sortable = false);

QVBoxLayout* make_page_layout(QWidget* page);
QVBoxLayout* make_subpage_layout(QWidget* page);
void add_page_header(
    QVBoxLayout* layout,
    const QString& title,
    const QString& subtitle);

}

#endif
