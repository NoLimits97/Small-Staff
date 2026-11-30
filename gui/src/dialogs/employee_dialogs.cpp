#include "dialogs.hpp"

#include "gui_format.hpp"
#include "money_formatter.hpp"
#include "mk/repositories.hpp"
#include "ui_helpers.hpp"

#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <exception>
#include <optional>
#include <stdexcept>
#include <vector>

namespace mk::gui {

namespace {

void populate_combo(
    QComboBox* combo,
    const QStringList& names,
    const std::vector<int64_t>& ids,
    int64_t selected_id,
    bool add_empty) {
    if (add_empty) {
        combo->addItem(QStringLiteral("Без набора"), QVariant());
    }
    const qsizetype count =
        qMin(names.size(), static_cast<qsizetype>(ids.size()));
    for (qsizetype index = 0; index < count; ++index) {
        combo->addItem(
            names[index],
            QVariant::fromValue(
                static_cast<qlonglong>(ids[index])));
    }
    const int selected_index = combo->findData(
        QVariant::fromValue(
            static_cast<qlonglong>(selected_id)));
    if (selected_index >= 0) {
        combo->setCurrentIndex(selected_index);
    }
}

}

bool create_employee_dialog(
    QWidget* parent,
    Database& database,
    int64_t org_id,
    int64_t& created_id) {
    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("Создать сотрудника"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;

    auto* number = new QLineEdit(&dialog);
    auto* full_name = new QLineEdit(&dialog);
    form->addRow(QStringLiteral("Табельный номер:"), number);
    form->addRow(QStringLiteral("ФИО:"), full_name);

    auto* department = new QComboBox(&dialog);
    auto* position = new QComboBox(&dialog);
    auto* employment_kind = new QComboBox(&dialog);
    auto* schedule = new QComboBox(&dialog);
    auto* preset = new QComboBox(&dialog);
    preset->addItem(QStringLiteral("Без набора"), QVariant());

    try {
        for (const Department& value : list_departments(database, org_id)) {
            department->addItem(
                QString::fromStdString(value.name),
                QVariant::fromValue(static_cast<qlonglong>(value.id)));
        }
        for (const Position& value : list_positions(database)) {
            position->addItem(
                QString::fromStdString(value.name),
                QVariant::fromValue(static_cast<qlonglong>(value.id)));
        }
        for (const EmploymentKind& value : list_employment_kinds(database)) {
            employment_kind->addItem(
                QString::fromStdString(value.name),
                QVariant::fromValue(static_cast<qlonglong>(value.id)));
        }
        for (const WorkSchedule& value : list_work_schedules(database)) {
            schedule->addItem(
                QString::fromStdString(value.name),
                QVariant::fromValue(static_cast<qlonglong>(value.id)));
        }
        for (const PayrollPreset& value : list_payroll_presets(database)) {
            preset->addItem(
                QString::fromStdString(value.name),
                QVariant::fromValue(static_cast<qlonglong>(value.id)));
        }
    } catch (const std::exception& error) {
        QMessageBox::critical(
            &dialog,
            QStringLiteral("Ошибка загрузки справочников"),
            QString::fromUtf8(error.what()));
        return false;
    }

    if (department->count() == 0 ||
        position->count() == 0 ||
        employment_kind->count() == 0 ||
        schedule->count() == 0) {
        QMessageBox::warning(
            &dialog,
            QStringLiteral("Создать сотрудника"),
            QStringLiteral(
                "Для создания сотрудника нужны подразделение, "
                "должность, вид занятости и график работы."));
        return false;
    }

    form->addRow(QStringLiteral("Подразделение:"), department);
    form->addRow(QStringLiteral("Должность:"), position);
    form->addRow(QStringLiteral("Вид занятости:"), employment_kind);
    form->addRow(QStringLiteral("График работы:"), schedule);
    form->addRow(QStringLiteral("Набор начислений:"), preset);

    auto* rate = new QLineEdit(&dialog);
    rate->setPlaceholderText(QStringLiteral("0,00"));
    form->addRow(QStringLiteral("Ставка:"), rate);

    auto* rate_unit = new QComboBox(&dialog);
    rate_unit->addItem(
        QStringLiteral("В месяц"), static_cast<int>(RateUnit::Month));
    rate_unit->addItem(
        QStringLiteral("В день"), static_cast<int>(RateUnit::Day));
    rate_unit->addItem(
        QStringLiteral("В час"), static_cast<int>(RateUnit::Hour));
    form->addRow(QStringLiteral("Единица ставки:"), rate_unit);

    auto* hire_date = new QDateEdit(&dialog);
    hire_date->setCalendarPopup(true);
    hire_date->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    hire_date->setMinimumDate(QDate(1, 1, 1));
    hire_date->setMaximumDate(QDate(9999, 12, 31));
    hire_date->setDate(QDate::currentDate());
    form->addRow(QStringLiteral("Дата приёма:"), hire_date);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        const QString trimmed_number = number->text().trimmed();
        const QString trimmed_name = full_name->text().trimmed();
        if (trimmed_number.isEmpty() || trimmed_name.isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Создать сотрудника"),
                QStringLiteral("Введите табельный номер и ФИО."));
            return;
        }

        const MoneyParseResult parsed_rate = parse_money(rate->text());
        if (!parsed_rate.value.has_value()) {
            QMessageBox::warning(
                &dialog, QStringLiteral("Ставка"), parsed_rate.error);
            return;
        }
        if (parsed_rate.value->cents < 0) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Ставка"),
                QStringLiteral("Ставка не может быть отрицательной."));
            return;
        }

        Employee employee;
        employee.personnel_number = trimmed_number.toStdString();
        employee.full_name = trimmed_name.toStdString();
        employee.org_id = org_id;
        employee.department_id = department->currentData().toLongLong();
        employee.position_id = position->currentData().toLongLong();
        employee.employment_kind_id = employment_kind->currentData().toLongLong();
        employee.work_schedule_id = schedule->currentData().toLongLong();
        if (preset->currentIndex() > 0) {
            employee.payroll_preset_id = preset->currentData().toLongLong();
        }
        employee.rate = *parsed_rate.value;
        employee.rate_unit =
            static_cast<RateUnit>(rate_unit->currentData().toInt());
        const QDate date = hire_date->date();
        employee.hire_date = Date(date.year(), date.month(), date.day());

        try {
            created_id = create_employee(database, employee);
            dialog.accept();
        } catch (const std::exception& error) {
            QMessageBox::critical(
                &dialog,
                QStringLiteral("Ошибка создания сотрудника"),
                QString::fromUtf8(error.what()));
        }
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    return dialog.exec() == QDialog::Accepted;
}
bool transfer_employee_dialog(
    QWidget* parent,
    Database& database,
    int64_t org_id,
    int64_t employee_id,
    const QString& employee_name) {
    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("Перевод сотрудника"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;

    auto* name_label = new QLabel(employee_name, &dialog);
    form->addRow(QStringLiteral("Сотрудник:"), name_label);

    auto* date = create_date_edit(&dialog);
    form->addRow(QStringLiteral("Дата перевода:"), date);

    auto* department = new QComboBox(&dialog);
    auto* position = new QComboBox(&dialog);
    auto* employment_kind = new QComboBox(&dialog);
    auto* schedule = new QComboBox(&dialog);
    auto* preset = new QComboBox(&dialog);

    QStringList department_names;
    std::vector<int64_t> department_ids;
    QStringList position_names;
    std::vector<int64_t> position_ids;
    QStringList kind_names;
    std::vector<int64_t> kind_ids;
    QStringList schedule_names;
    std::vector<int64_t> schedule_ids;
    QStringList preset_names;
    std::vector<int64_t> preset_ids;
    int64_t current_department_id = 0;
    int64_t current_position_id = 0;
    int64_t current_kind_id = 0;
    int64_t current_schedule_id = 0;
    std::optional<int64_t> current_preset_id;

    try {
        const auto saved_employee = read_employee(database, employee_id);
        if (!saved_employee.has_value()) {
            throw std::runtime_error("сотрудник не найден");
        }
        current_department_id = saved_employee->department_id;
        current_position_id = saved_employee->position_id;
        current_kind_id = saved_employee->employment_kind_id;
        current_schedule_id = saved_employee->work_schedule_id;
        current_preset_id = saved_employee->payroll_preset_id;

        for (const Department& value : list_departments(database, org_id)) {
            department_names << QString::fromStdString(value.name);
            department_ids.push_back(value.id);
        }
        for (const Position& value : list_positions(database)) {
            position_names << QString::fromStdString(value.name);
            position_ids.push_back(value.id);
        }
        for (const EmploymentKind& value : list_employment_kinds(database)) {
            kind_names << QString::fromStdString(value.name);
            kind_ids.push_back(value.id);
        }
        for (const WorkSchedule& value : list_work_schedules(database)) {
            schedule_names << QString::fromStdString(value.name);
            schedule_ids.push_back(value.id);
        }
        for (const PayrollPreset& value : list_payroll_presets(database)) {
            preset_names << QString::fromStdString(value.name);
            preset_ids.push_back(value.id);
        }
    } catch (const std::exception& error) {
        QMessageBox::critical(
            &dialog,
            QStringLiteral("Ошибка загрузки справочников"),
            QString::fromUtf8(error.what()));
        return false;
    }

    if (department_ids.empty() || position_ids.empty() ||
        kind_ids.empty() || schedule_ids.empty()) {
        QMessageBox::warning(
            &dialog,
            QStringLiteral("Перевод сотрудника"),
            QStringLiteral(
                "Для перевода нужны подразделение, должность, "
                "вид занятости и график работы."));
        return false;
    }

    populate_combo(department, department_names, department_ids,
                   current_department_id, false);
    populate_combo(position, position_names, position_ids,
                   current_position_id, false);
    populate_combo(employment_kind, kind_names, kind_ids,
                   current_kind_id, false);
    populate_combo(schedule, schedule_names, schedule_ids,
                   current_schedule_id, false);
    populate_combo(preset, preset_names, preset_ids,
                   current_preset_id.value_or(0), true);

    form->addRow(QStringLiteral("Подразделение:"), department);
    form->addRow(QStringLiteral("Должность:"), position);
    form->addRow(QStringLiteral("Вид занятости:"), employment_kind);
    form->addRow(QStringLiteral("График работы:"), schedule);
    form->addRow(QStringLiteral("Набор начислений:"), preset);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        try {
            std::optional<int64_t> preset_id;
            if (preset->currentIndex() > 0) {
                preset_id = preset->currentData().toLongLong();
            }
            transfer_employee(
                database,
                org_id,
                employee_id,
                date_from_qdate(date->date()),
                department->currentData().toLongLong(),
                position->currentData().toLongLong(),
                employment_kind->currentData().toLongLong(),
                schedule->currentData().toLongLong(),
                preset_id);
            dialog.accept();
        } catch (const std::exception& error) {
            QMessageBox::critical(
                &dialog,
                QStringLiteral("Ошибка перевода"),
                QString::fromUtf8(error.what()));
        }
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    return dialog.exec() == QDialog::Accepted;
}
bool change_rate_dialog(
    QWidget* parent,
    Database& database,
    int64_t org_id,
    int64_t employee_id,
    const QString& employee_name,
    Money current_rate,
    RateUnit current_unit) {
    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("Изменение ставки"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;

    auto* name_label = new QLabel(employee_name, &dialog);
    form->addRow(QStringLiteral("Сотрудник:"), name_label);

    auto* date = create_date_edit(&dialog);
    form->addRow(QStringLiteral("Дата изменения:"), date);

    auto* rate = new QLineEdit(&dialog);
    rate->setText(format_money(current_rate));
    form->addRow(QStringLiteral("Новая ставка:"), rate);

    auto* rate_unit = new QComboBox(&dialog);
    rate_unit->addItem(
        QStringLiteral("В месяц"), static_cast<int>(RateUnit::Month));
    rate_unit->addItem(
        QStringLiteral("В день"), static_cast<int>(RateUnit::Day));
    rate_unit->addItem(
        QStringLiteral("В час"), static_cast<int>(RateUnit::Hour));
    const int unit_index = rate_unit->findData(
        static_cast<int>(current_unit));
    if (unit_index >= 0) {
        rate_unit->setCurrentIndex(unit_index);
    }
    form->addRow(QStringLiteral("Единица ставки:"), rate_unit);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        const MoneyParseResult parsed = parse_money(rate->text());
        if (!parsed.value.has_value()) {
            QMessageBox::warning(
                &dialog, QStringLiteral("Ставка"), parsed.error);
            return;
        }
        try {
            change_employee_rate(
                database,
                org_id,
                employee_id,
                date_from_qdate(date->date()),
                *parsed.value,
                static_cast<RateUnit>(
                    rate_unit->currentData().toInt()));
            dialog.accept();
        } catch (const std::exception& error) {
            QMessageBox::critical(
                &dialog,
                QStringLiteral("Ошибка изменения ставки"),
                QString::fromUtf8(error.what()));
        }
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    return dialog.exec() == QDialog::Accepted;
}
bool terminate_employee_dialog(
    QWidget* parent,
    Database& database,
    int64_t org_id,
    int64_t employee_id,
    const QString& employee_name) {
    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("Увольнение сотрудника"));
    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;

    auto* name_label = new QLabel(employee_name, &dialog);
    form->addRow(QStringLiteral("Сотрудник:"), name_label);

    auto* date = create_date_edit(&dialog);
    form->addRow(QStringLiteral("Дата увольнения:"), date);

    auto* reason = new QComboBox(&dialog);
    reason->addItem(QStringLiteral("Без причины"), QVariant());
    try {
        for (const TerminationReason& value :
             list_termination_reasons(database)) {
            reason->addItem(
                QString::fromStdString(value.name),
                QVariant::fromValue(
                    static_cast<qlonglong>(value.id)));
        }
    } catch (const std::exception& error) {
        QMessageBox::critical(
            &dialog,
            QStringLiteral("Ошибка загрузки причин"),
            QString::fromUtf8(error.what()));
        return false;
    }
    form->addRow(QStringLiteral("Причина:"), reason);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        try {
            std::optional<int64_t> reason_id;
            if (reason->currentIndex() > 0) {
                reason_id = reason->currentData().toLongLong();
            }
            terminate_employee(
                database,
                org_id,
                employee_id,
                date_from_qdate(date->date()),
                reason_id);
            dialog.accept();
        } catch (const std::exception& error) {
            QMessageBox::critical(
                &dialog,
                QStringLiteral("Ошибка увольнения"),
                QString::fromUtf8(error.what()));
        }
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    return dialog.exec() == QDialog::Accepted;
}
void employee_card_dialog(
    QWidget* parent,
    Database& database,
    int64_t org_id,
    int64_t employee_id,
    const std::function<void()>& refresh_list) {
    const auto initial = read_employee(database, employee_id);
    if (!initial.has_value() || initial->org_id != org_id) {
        QMessageBox::information(
            parent,
            QStringLiteral("Карточка сотрудника"),
            QStringLiteral("Сотрудник не найден в выбранной организации."));
        return;
    }

    QDialog dialog(parent);
    dialog.setWindowTitle(QStringLiteral("Карточка сотрудника"));
    dialog.resize(620, 620);
    auto* layout = new QVBoxLayout(&dialog);

    auto* identity_group =
        new QGroupBox(QStringLiteral("Основные данные"), &dialog);
    auto* identity_form = new QFormLayout(identity_group);
    auto* number = new QLineEdit(identity_group);
    auto* full_name = new QLineEdit(identity_group);
    identity_form->addRow(QStringLiteral("Табельный номер:"), number);
    identity_form->addRow(QStringLiteral("ФИО:"), full_name);
    layout->addWidget(identity_group);

    auto* current_group =
        new QGroupBox(QStringLiteral("Текущее состояние"), &dialog);
    auto* current_form = new QFormLayout(current_group);
    auto* status_label = new QLabel(current_group);
    auto* org_label = new QLabel(current_group);
    auto* department_label = new QLabel(current_group);
    auto* position_label = new QLabel(current_group);
    auto* kind_label = new QLabel(current_group);
    auto* schedule_label = new QLabel(current_group);
    auto* preset_label = new QLabel(current_group);
    auto* rate_label = new QLabel(current_group);
    auto* hire_label = new QLabel(current_group);
    auto* termination_label = new QLabel(current_group);
    current_form->addRow(QStringLiteral("Статус:"), status_label);
    current_form->addRow(QStringLiteral("Организация:"), org_label);
    current_form->addRow(QStringLiteral("Подразделение:"), department_label);
    current_form->addRow(QStringLiteral("Должность:"), position_label);
    current_form->addRow(QStringLiteral("Вид занятости:"), kind_label);
    current_form->addRow(QStringLiteral("График работы:"), schedule_label);
    current_form->addRow(QStringLiteral("Набор начислений:"), preset_label);
    current_form->addRow(QStringLiteral("Ставка:"), rate_label);
    current_form->addRow(QStringLiteral("Дата приёма:"), hire_label);
    current_form->addRow(QStringLiteral("Дата увольнения:"), termination_label);
    layout->addWidget(current_group);

    auto* history_group =
        new QGroupBox(QStringLiteral("История кадровых событий"), &dialog);
    auto* history_layout = new QVBoxLayout(history_group);
    auto* history_table = new QTableWidget(history_group);
    setup_table(
        history_table,
        {QStringLiteral("Дата"),
         QStringLiteral("Событие"),
         QStringLiteral("Детали")});
    setup_columns(history_table, 2);
    history_table->setMinimumHeight(160);
    history_layout->addWidget(history_table);
    layout->addWidget(history_group);

    auto* operations_layout = new QHBoxLayout;
    auto* transfer_button =
        new QPushButton(QStringLiteral("Перевести"), &dialog);
    auto* rate_button =
        new QPushButton(QStringLiteral("Изменить ставку"), &dialog);
    auto* terminate_button =
        new QPushButton(QStringLiteral("Уволить"), &dialog);
    operations_layout->addWidget(transfer_button);
    operations_layout->addWidget(rate_button);
    operations_layout->addWidget(terminate_button);
    operations_layout->addStretch();
    layout->addLayout(operations_layout);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Save | QDialogButtonBox::Close, &dialog);
    buttons->button(QDialogButtonBox::Save)
        ->setText(QStringLiteral("Сохранить"));
    buttons->button(QDialogButtonBox::Close)
        ->setText(QStringLiteral("Закрыть"));
    layout->addWidget(buttons);

    std::vector<Department> departments;
    std::vector<Position> positions;
    std::vector<EmploymentKind> employment_kinds;
    std::vector<WorkSchedule> work_schedules;
    std::vector<PayrollPreset> payroll_presets;
    std::vector<TerminationReason> termination_reasons;
    std::vector<Org> organizations;

    Employee current = *initial;

    const auto fill_state = [&]() {
        status_label->setText(employee_status_text(current));
        const auto org_it = std::find_if(
            organizations.begin(),
            organizations.end(),
            [&](const Org& value) { return value.id == current.org_id; });
        org_label->setText(
            org_it != organizations.end()
                ? QString::fromStdString(org_it->name)
                : QStringLiteral("№%1").arg(current.org_id));
        department_label->setText(
            department_name_or_placeholder(
                departments, current.department_id));
        position_label->setText(
            position_name_or_placeholder(
                positions, current.position_id));
        kind_label->setText(
            employment_kind_name_or_placeholder(
                employment_kinds, current.employment_kind_id));
        schedule_label->setText(
            work_schedule_name_or_placeholder(
                work_schedules, current.work_schedule_id));
        preset_label->setText(
            preset_name_or_placeholder(
                payroll_presets, current.payroll_preset_id));
        rate_label->setText(
            QStringLiteral("%1 (%2)")
                .arg(format_money(current.rate),
                     format_rate_unit(current.rate_unit)));
        hire_label->setText(format_date(current.hire_date));
        termination_label->setText(
            current.termination_date.has_value()
                ? format_date(*current.termination_date)
                : QStringLiteral("—"));

        const bool terminated = current.termination_date.has_value();
        number->setEnabled(!terminated);
        full_name->setEnabled(!terminated);
        buttons->button(QDialogButtonBox::Save)->setEnabled(!terminated);
        transfer_button->setEnabled(!terminated);
        rate_button->setEnabled(!terminated);
        terminate_button->setEnabled(!terminated);
    };

    const auto fill_history = [&]() {
        history_table->setRowCount(0);
        try {
            for (const EmploymentEvent& event :
                 list_employment_events(database, employee_id)) {
                const int row = history_table->rowCount();
                history_table->insertRow(row);
                history_table->setItem(
                    row, 0,
                    new QTableWidgetItem(format_date(event.date)));
                history_table->setItem(
                    row, 1,
                    new QTableWidgetItem(format_event_kind(event.kind)));

                QStringList details;
                if (event.kind == EventKind::Transfer) {
                    details
                        << department_name_or_placeholder(
                            departments,
                            event.department_id.value_or(0))
                        << position_name_or_placeholder(
                            positions,
                            event.position_id.value_or(0));
                } else if (event.kind == EventKind::ChangeSalary &&
                           event.rate.has_value()) {
                    details << QStringLiteral("%1 (%2)")
                        .arg(format_money(*event.rate),
                             event.rate_unit.has_value()
                                 ? format_rate_unit(*event.rate_unit)
                                 : QStringLiteral("?"));
                } else if (event.kind == EventKind::Termination &&
                           event.termination_reason_id.has_value()) {
                    const auto reason_it = std::find_if(
                        termination_reasons.begin(),
                        termination_reasons.end(),
                        [&](const TerminationReason& value) {
                            return value.id ==
                                *event.termination_reason_id;
                        });
                    details << (
                        reason_it != termination_reasons.end()
                            ? QString::fromStdString(reason_it->name)
                            : QStringLiteral("№%1")
                                .arg(*event.termination_reason_id));
                }
                history_table->setItem(
                    row, 2,
                    new QTableWidgetItem(details.join(QStringLiteral(", "))));
            }
        } catch (const std::exception& error) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Ошибка загрузки истории"),
                QString::fromUtf8(error.what()));
        }
    };

    const auto reload_employee = [&]() -> bool {
        try {
            const auto saved = read_employee(database, employee_id);
            if (!saved.has_value()) {
                return false;
            }
            current = *saved;
            number->setText(QString::fromStdString(current.personnel_number));
            full_name->setText(QString::fromStdString(current.full_name));
            fill_state();
            fill_history();
            return true;
        } catch (const std::exception& error) {
            QMessageBox::critical(
                &dialog,
                QStringLiteral("Ошибка загрузки сотрудника"),
                QString::fromUtf8(error.what()));
            return false;
        }
    };

    const auto on_transfer = [&]() {
        if (transfer_employee_dialog(
                &dialog,
                database,
                org_id,
                employee_id,
                QString::fromStdString(current.full_name)) &&
            reload_employee()) {
            refresh_list();
        }
    };
    const auto on_rate = [&]() {
        if (change_rate_dialog(
                &dialog,
                database,
                org_id,
                employee_id,
                QString::fromStdString(current.full_name),
                current.rate,
                current.rate_unit) &&
            reload_employee()) {
            refresh_list();
        }
    };
    const auto on_terminate = [&]() {
        if (terminate_employee_dialog(
                &dialog,
                database,
                org_id,
                employee_id,
                QString::fromStdString(current.full_name)) &&
            reload_employee()) {
            refresh_list();
        }
    };

    QObject::connect(
        transfer_button, &QPushButton::clicked, &dialog, on_transfer);
    QObject::connect(
        rate_button, &QPushButton::clicked, &dialog, on_rate);
    QObject::connect(
        terminate_button, &QPushButton::clicked, &dialog, on_terminate);
    QObject::connect(
        buttons->button(QDialogButtonBox::Save),
        &QPushButton::clicked,
        &dialog,
        [&]() {
            const QString trimmed_number = number->text().trimmed();
            const QString trimmed_name = full_name->text().trimmed();
            try {
                update_employee_identity(
                    database,
                    org_id,
                    employee_id,
                    trimmed_number.toStdString(),
                    trimmed_name.toStdString());
                if (reload_employee()) {
                    refresh_list();
                }
            } catch (const std::exception& error) {
                QMessageBox::critical(
                    &dialog,
                    QStringLiteral("Ошибка сохранения"),
                    QString::fromUtf8(error.what()));
            }
        });
    QObject::connect(
        buttons->button(QDialogButtonBox::Close),
        &QPushButton::clicked,
        &dialog,
        &QDialog::reject);

    try {
        departments = list_departments(database, org_id);
        positions = list_positions(database);
        employment_kinds = list_employment_kinds(database);
        work_schedules = list_work_schedules(database);
        payroll_presets = list_payroll_presets(database);
        termination_reasons = list_termination_reasons(database);
        organizations = list_orgs(database);
    } catch (const std::exception& error) {
        QMessageBox::critical(
            &dialog,
            QStringLiteral("Ошибка загрузки справочников"),
            QString::fromUtf8(error.what()));
        return;
    }

    number->setText(QString::fromStdString(current.personnel_number));
    full_name->setText(QString::fromStdString(current.full_name));
    fill_state();
    fill_history();

    dialog.exec();
}

}
