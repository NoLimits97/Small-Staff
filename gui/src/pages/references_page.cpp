#include "main_window.hpp"

#include "dialogs/dialogs.hpp"
#include "gui_format.hpp"
#include "mk/repositories.hpp"
#include "mk/schedule_template.hpp"
#include "section_page.hpp"
#include "ui_helpers.hpp"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVariant>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace mk::gui {

namespace {

std::optional<int64_t> selected_id(QTableWidget* table) {
    const int row = table->currentRow();
    if (row < 0) {
        return std::nullopt;
    }
    const QTableWidgetItem* item = table->item(row, 0);
    if (item == nullptr) {
        return std::nullopt;
    }
    return item->data(Qt::UserRole).toLongLong();
}
void fill_reference_table(
    QTableWidget* table,
    const std::vector<std::pair<int64_t, QStringList>>& rows) {
    table->setRowCount(0);
    for (const auto& [id, cells] : rows) {
        const int row = table->rowCount();
        table->insertRow(row);
        auto* id_item = new QTableWidgetItem(QString::number(id));
        id_item->setData(
            Qt::UserRole,
            QVariant::fromValue(static_cast<qlonglong>(id)));
        table->setItem(row, 0, id_item);
        for (int column = 0; column < cells.size(); ++column) {
            table->setItem(
                row, column + 1, new QTableWidgetItem(cells[column]));
        }
    }
}
void show_reference_error(
    QWidget* parent,
    const QString& operation,
    const std::exception& error) {
    QMessageBox::critical(
        parent,
        operation,
        QStringLiteral(
            "Операция не выполнена. Если запись используется "
            "в кадровых данных, удалять её нельзя.\n\n%1")
            .arg(QString::fromUtf8(error.what())));
}
ReferenceWidgets create_reference_page(
    const QString& title,
    const QString& subtitle,
    const QStringList& headers) {
    ReferenceWidgets widgets;
    widgets.page = new QWidget;
    auto* layout = make_subpage_layout(widgets.page);
    add_page_header(layout, title, subtitle);

    auto* card = new QFrame(widgets.page);
    card->setObjectName(QStringLiteral("infoCard"));
    auto* card_layout = new QVBoxLayout(card);
    card_layout->setContentsMargins(16, 16, 16, 16);
    card_layout->setSpacing(10);

    widgets.table = new QTableWidget(card);
    setup_table(widgets.table, headers);
    setup_columns(widgets.table, headers.size() - 1);
    card_layout->addWidget(widgets.table);

    auto* buttons = new QHBoxLayout;
    widgets.add_button = new QPushButton(QStringLiteral("Добавить"), card);
    widgets.edit_button = new QPushButton(QStringLiteral("Изменить"), card);
    widgets.remove_button = new QPushButton(QStringLiteral("Удалить"), card);
    widgets.refresh_button = new QPushButton(QStringLiteral("Обновить"), card);
    buttons->addWidget(widgets.add_button);
    buttons->addWidget(widgets.edit_button);
    buttons->addWidget(widgets.remove_button);
    buttons->addWidget(widgets.refresh_button);
    buttons->addStretch();
    card_layout->addLayout(buttons);

    layout->addWidget(card, 1);
    return widgets;
}

}

QWidget* MainWindow::create_references_page() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("references_tab"));
    page->setAutoFillBackground(true);
    auto* layout = make_page_layout(page);

    references_status_label_ = new QLabel(page);
    references_status_label_->setObjectName(QStringLiteral("pageStatus"));
    references_status_label_->setWordWrap(true);
    layout->addWidget(references_status_label_);

    auto* sections = new SectionPage(page);

    auto* positions_page = new QWidget;
    auto* positions_layout = make_subpage_layout(positions_page);
    add_page_header(
        positions_layout,
        QStringLiteral("Должности"),
        QStringLiteral("Справочник должностей организации"));

    auto* positions_card = new QFrame(positions_page);
    positions_card->setObjectName(QStringLiteral("infoCard"));
    auto* positions_card_layout = new QVBoxLayout(positions_card);
    positions_card_layout->setContentsMargins(16, 16, 16, 16);
    positions_card_layout->setSpacing(10);
    positions_table_ = new QTableWidget(positions_card);
    setup_table(
        positions_table_,
        {QStringLiteral("ID"), QStringLiteral("Название")});
    setup_columns(positions_table_, 1);
    positions_card_layout->addWidget(positions_table_);
    auto* positions_buttons = new QHBoxLayout;
    add_position_button_ =
        new QPushButton(QStringLiteral("Добавить"), positions_card);
    edit_position_button_ =
        new QPushButton(QStringLiteral("Изменить"), positions_card);
    remove_position_button_ =
        new QPushButton(QStringLiteral("Удалить"), positions_card);
    refresh_positions_button_ =
        new QPushButton(QStringLiteral("Обновить"), positions_card);
    positions_buttons->addWidget(add_position_button_);
    positions_buttons->addWidget(edit_position_button_);
    positions_buttons->addWidget(remove_position_button_);
    positions_buttons->addWidget(refresh_positions_button_);
    positions_buttons->addStretch();
    positions_card_layout->addLayout(positions_buttons);
    positions_layout->addWidget(positions_card, 1);

    auto* schedules_page = new QWidget;
    auto* schedules_layout = make_subpage_layout(schedules_page);
    add_page_header(
        schedules_layout,
        QStringLiteral("Графики работы"),
        QStringLiteral("Графики и нормы рабочего времени"));

    auto* schedules_card = new QFrame(schedules_page);
    schedules_card->setObjectName(QStringLiteral("infoCard"));
    auto* schedules_card_layout = new QVBoxLayout(schedules_card);
    schedules_card_layout->setContentsMargins(16, 16, 16, 16);
    schedules_card_layout->setSpacing(10);
    work_schedules_table_ = new QTableWidget(schedules_card);
    setup_table(
        work_schedules_table_,
        {QStringLiteral("ID"),
         QStringLiteral("Название"),
         QStringLiteral("Тип"),
         QStringLiteral("Минут в день"),
         QStringLiteral("Цикл"),
         QStringLiteral("Опорная дата")});
    setup_columns(work_schedules_table_, 1);
    schedules_card_layout->addWidget(work_schedules_table_);
    auto* schedules_buttons = new QHBoxLayout;
    add_work_schedule_button_ =
        new QPushButton(QStringLiteral("Добавить"), schedules_card);
    edit_work_schedule_button_ =
        new QPushButton(QStringLiteral("Изменить"), schedules_card);
    remove_work_schedule_button_ =
        new QPushButton(QStringLiteral("Удалить"), schedules_card);
    refresh_work_schedules_button_ =
        new QPushButton(QStringLiteral("Обновить"), schedules_card);
    schedules_buttons->addWidget(add_work_schedule_button_);
    schedules_buttons->addWidget(edit_work_schedule_button_);
    schedules_buttons->addWidget(remove_work_schedule_button_);
    schedules_buttons->addWidget(refresh_work_schedules_button_);
    schedules_buttons->addStretch();
    schedules_card_layout->addLayout(schedules_buttons);
    schedules_layout->addWidget(schedules_card, 1);

    schedule_templates_ = create_reference_page(
        QStringLiteral("Шаблоны графиков"),
        QStringLiteral(
            "Рабочий день и чередование дней, на основе которых "
            "создаётся график"),
        {QStringLiteral("ID"),
         QStringLiteral("Название"),
         QStringLiteral("Тип"),
         QStringLiteral("Рабочий день"),
         QStringLiteral("Обед"),
         QStringLiteral("Норма"),
         QStringLiteral("Цикл")});
    connect(schedule_templates_.add_button, &QPushButton::clicked,
            this, [this]() { add_schedule_template(); });
    connect(schedule_templates_.edit_button, &QPushButton::clicked,
            this, [this]() { edit_schedule_template(); });
    connect(schedule_templates_.remove_button, &QPushButton::clicked,
            this, [this]() { remove_schedule_template(); });
    connect(schedule_templates_.refresh_button, &QPushButton::clicked,
            this, [this]() { refresh_schedule_templates(); });

    departments_ = create_reference_page(
        QStringLiteral("Подразделения"),
        QStringLiteral("Подразделения выбранной организации"),
        {QStringLiteral("ID"), QStringLiteral("Название")});
    connect(departments_.add_button, &QPushButton::clicked,
            this, [this]() { add_department(); });
    connect(departments_.edit_button, &QPushButton::clicked,
            this, [this]() { edit_department(); });
    connect(departments_.remove_button, &QPushButton::clicked,
            this, [this]() { remove_department(); });
    connect(departments_.refresh_button, &QPushButton::clicked,
            this, [this]() { refresh_departments(); });

    employment_kinds_ = create_reference_page(
        QStringLiteral("Виды занятости"),
        QStringLiteral("Основное место работы, совместительство и подобное"),
        {QStringLiteral("ID"),
         QStringLiteral("Код"),
         QStringLiteral("Название")});
    connect(employment_kinds_.add_button, &QPushButton::clicked,
            this, [this]() { add_employment_kind(); });
    connect(employment_kinds_.edit_button, &QPushButton::clicked,
            this, [this]() { edit_employment_kind(); });
    connect(employment_kinds_.remove_button, &QPushButton::clicked,
            this, [this]() { remove_employment_kind(); });
    connect(employment_kinds_.refresh_button, &QPushButton::clicked,
            this, [this]() { refresh_employment_kinds(); });

    absence_kinds_ = create_reference_page(
        QStringLiteral("Виды отсутствий"),
        QStringLiteral("Больничные, отпуска и другие причины неявки"),
        {QStringLiteral("ID"),
         QStringLiteral("Код"),
         QStringLiteral("Название"),
         QStringLiteral("Оплачивается")});
    connect(absence_kinds_.add_button, &QPushButton::clicked,
            this, [this]() { add_absence_kind(); });
    connect(absence_kinds_.edit_button, &QPushButton::clicked,
            this, [this]() { edit_absence_kind(); });
    connect(absence_kinds_.remove_button, &QPushButton::clicked,
            this, [this]() { remove_absence_kind(); });
    connect(absence_kinds_.refresh_button, &QPushButton::clicked,
            this, [this]() { refresh_absence_kinds(); });

    sections->add_page(
        QStringLiteral("Подразделения"), departments_.page);
    sections->add_page(
        QStringLiteral("Должности"), positions_page);
    sections->add_page(
        QStringLiteral("Графики работы"), schedules_page);
    sections->add_page(
        QStringLiteral("Шаблоны графиков"), schedule_templates_.page);
    sections->add_page(
        QStringLiteral("Виды занятости"), employment_kinds_.page);
    sections->add_page(
        QStringLiteral("Виды отсутствий"), absence_kinds_.page);
    layout->addWidget(sections, 1);
    return page;
}
void MainWindow::refresh_departments() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        update_reference_access();
        return;
    }
    try {
        std::vector<std::pair<int64_t, QStringList>> rows;
        for (const Department& value :
             list_departments(database_, *selected_org_id_)) {
            rows.emplace_back(
                value.id,
                QStringList{QString::fromStdString(value.name)});
        }
        fill_reference_table(departments_.table, rows);
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка загрузки подразделений"), error);
    }
}

void MainWindow::add_department() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        return;
    }
    Department department;
    department.org_id = *selected_org_id_;
    if (!edit_department_dialog(this, department)) {
        return;
    }
    try {
        (void)create_department(database_, department);
        refresh_departments();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка добавления подразделения"), error);
    }
}

void MainWindow::edit_department() {
    const auto id = selected_id(departments_.table);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Подразделения"),
            QStringLiteral("Выберите подразделение."));
        return;
    }
    try {
        auto department = read_department(database_, *id);
        if (!department.has_value()) {
            throw std::runtime_error("department not found");
        }
        if (edit_department_dialog(this, *department)) {
            update_department(database_, *department);
            refresh_departments();
        }
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка изменения подразделения"), error);
    }
}

void MainWindow::remove_department() {
    const auto id = selected_id(departments_.table);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Подразделения"),
            QStringLiteral("Выберите подразделение."));
        return;
    }
    if (QMessageBox::question(
            this,
            QStringLiteral("Удалить подразделение"),
            QStringLiteral("Удалить выбранное подразделение?")) !=
        QMessageBox::Yes) {
        return;
    }
    try {
        delete_department(database_, *id);
        refresh_departments();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка удаления подразделения"), error);
    }
}

void MainWindow::refresh_employment_kinds() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        update_reference_access();
        return;
    }
    try {
        std::vector<std::pair<int64_t, QStringList>> rows;
        for (const EmploymentKind& value : list_employment_kinds(database_)) {
            rows.emplace_back(
                value.id,
                QStringList{
                    QString::fromStdString(value.code),
                    QString::fromStdString(value.name)});
        }
        fill_reference_table(employment_kinds_.table, rows);
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка загрузки видов занятости"), error);
    }
}

void MainWindow::add_employment_kind() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        return;
    }
    EmploymentKind kind;
    if (!edit_employment_kind_dialog(this, kind)) {
        return;
    }
    try {
        (void)create_employment_kind(database_, kind);
        refresh_employment_kinds();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка добавления вида занятости"), error);
    }
}

void MainWindow::edit_employment_kind() {
    const auto id = selected_id(employment_kinds_.table);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Виды занятости"),
            QStringLiteral("Выберите вид занятости."));
        return;
    }
    try {
        auto kind = read_employment_kind(database_, *id);
        if (!kind.has_value()) {
            throw std::runtime_error("employment kind not found");
        }
        if (edit_employment_kind_dialog(this, *kind)) {
            update_employment_kind(database_, *kind);
            refresh_employment_kinds();
        }
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка изменения вида занятости"), error);
    }
}

void MainWindow::remove_employment_kind() {
    const auto id = selected_id(employment_kinds_.table);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Виды занятости"),
            QStringLiteral("Выберите вид занятости."));
        return;
    }
    if (QMessageBox::question(
            this,
            QStringLiteral("Удалить вид занятости"),
            QStringLiteral("Удалить выбранный вид занятости?")) !=
        QMessageBox::Yes) {
        return;
    }
    try {
        delete_employment_kind(database_, *id);
        refresh_employment_kinds();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка удаления вида занятости"), error);
    }
}

void MainWindow::refresh_absence_kinds() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        update_reference_access();
        return;
    }
    try {
        std::vector<std::pair<int64_t, QStringList>> rows;
        for (const AbsenceKind& value : list_absence_kinds(database_)) {
            rows.emplace_back(
                value.id,
                QStringList{
                    QString::fromStdString(value.code),
                    QString::fromStdString(value.name),
                    value.paid ? QStringLiteral("Да")
                               : QStringLiteral("Нет")});
        }
        fill_reference_table(absence_kinds_.table, rows);
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка загрузки видов отсутствий"), error);
    }
}

void MainWindow::add_absence_kind() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        return;
    }
    AbsenceKind kind;
    if (!edit_absence_kind_dialog(this, kind)) {
        return;
    }
    try {
        (void)create_absence_kind(database_, kind);
        refresh_absence_kinds();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка добавления вида отсутствия"), error);
    }
}

void MainWindow::edit_absence_kind() {
    const auto id = selected_id(absence_kinds_.table);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Виды отсутствий"),
            QStringLiteral("Выберите вид отсутствия."));
        return;
    }
    try {
        auto kind = read_absence_kind(database_, *id);
        if (!kind.has_value()) {
            throw std::runtime_error("absence kind not found");
        }
        if (edit_absence_kind_dialog(this, *kind)) {
            update_absence_kind(database_, *kind);
            refresh_absence_kinds();
        }
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка изменения вида отсутствия"), error);
    }
}

void MainWindow::remove_absence_kind() {
    const auto id = selected_id(absence_kinds_.table);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Виды отсутствий"),
            QStringLiteral("Выберите вид отсутствия."));
        return;
    }
    if (QMessageBox::question(
            this,
            QStringLiteral("Удалить вид отсутствия"),
            QStringLiteral("Удалить выбранный вид отсутствия?")) !=
        QMessageBox::Yes) {
        return;
    }
    try {
        delete_absence_kind(database_, *id);
        refresh_absence_kinds();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка удаления вида отсутствия"), error);
    }
}

void MainWindow::refresh_positions() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        update_reference_access();
        return;
    }
    try {
        const std::vector<Position> positions = list_positions(database_);
        positions_table_->setRowCount(0);
        for (const Position& position : positions) {
            const int row = positions_table_->rowCount();
            positions_table_->insertRow(row);
            auto* id_item =
                new QTableWidgetItem(QString::number(position.id));
            id_item->setData(
                Qt::UserRole,
                QVariant::fromValue(static_cast<qlonglong>(position.id)));
            positions_table_->setItem(row, 0, id_item);
            positions_table_->setItem(
                row, 1,
                new QTableWidgetItem(
                    QString::fromStdString(position.name)));
        }
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка загрузки должностей"), error);
    }
}

void MainWindow::refresh_work_schedules() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        update_reference_access();
        return;
    }
    try {
        const std::vector<WorkSchedule> schedules =
            list_work_schedules(database_);
        work_schedules_table_->setRowCount(0);
        for (const WorkSchedule& schedule : schedules) {
            const int row = work_schedules_table_->rowCount();
            work_schedules_table_->insertRow(row);
            auto* id_item =
                new QTableWidgetItem(QString::number(schedule.id));
            id_item->setData(
                Qt::UserRole,
                QVariant::fromValue(static_cast<qlonglong>(schedule.id)));
            work_schedules_table_->setItem(row, 0, id_item);
            work_schedules_table_->setItem(
                row, 1,
                new QTableWidgetItem(
                    QString::fromStdString(schedule.name)));
            work_schedules_table_->setItem(
                row, 2,
                new QTableWidgetItem(
                    schedule.kind == ScheduleKind::FiveDay
                        ? QStringLiteral("Пятидневка")
                        : QStringLiteral("Сменный")));
            work_schedules_table_->setItem(
                row, 3,
                new QTableWidgetItem(
                    QString::number(schedule.normative_minutes_per_day)));
            work_schedules_table_->setItem(
                row, 4,
                new QTableWidgetItem(
                    QString::fromStdString(schedule.shift_cycle)));
            QString anchor_text;
            if (schedule.anchor_date.has_value()) {
                anchor_text = QDate(
                    schedule.anchor_date->year(),
                    schedule.anchor_date->month(),
                    schedule.anchor_date->day())
                    .toString(QStringLiteral("dd.MM.yyyy"));
            }
            work_schedules_table_->setItem(
                row, 5, new QTableWidgetItem(anchor_text));
        }
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка загрузки графиков"), error);
    }
}

void MainWindow::add_position() {
    if (!selected_org_id_.has_value()) {
        return;
    }
    Position position;
    if (!edit_position_dialog(this, position)) {
        return;
    }
    try {
        (void)create_position(database_, position);
        refresh_positions();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка добавления должности"), error);
    }
}

void MainWindow::edit_position() {
    const auto id = selected_id(positions_table_);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Должности"),
            QStringLiteral("Выберите должность."));
        return;
    }
    try {
        auto position = read_position(database_, *id);
        if (!position.has_value()) {
            throw std::runtime_error("должность не найдена");
        }
        if (edit_position_dialog(this, *position)) {
            update_position(database_, *position);
            refresh_positions();
        }
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка изменения должности"), error);
    }
}

void MainWindow::remove_position() {
    const auto id = selected_id(positions_table_);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Должности"),
            QStringLiteral("Выберите должность."));
        return;
    }
    if (QMessageBox::question(
            this,
            QStringLiteral("Удалить должность"),
            QStringLiteral("Удалить выбранную должность?")) !=
        QMessageBox::Yes) {
        return;
    }
    try {
        delete_position(database_, *id);
        refresh_positions();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка удаления должности"), error);
    }
}

void MainWindow::refresh_schedule_templates() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        update_reference_access();
        return;
    }
    try {
        std::vector<std::pair<int64_t, QStringList>> rows;
        for (const ScheduleTemplate& value :
             list_schedule_templates(database_)) {
            QString work_day = QStringLiteral("—");
            QString norm = QStringLiteral("—");
            try {
                work_day =
                    format_clock(value.start_minutes) +
                    QStringLiteral("–") +
                    format_clock(value.end_minutes);
                norm = format_minutes(template_norm_minutes(value));
            } catch (const std::exception&) {
            }

            rows.emplace_back(
                value.id,
                QStringList{
                    QString::fromStdString(value.name),
                    value.kind == ScheduleKind::FiveDay
                        ? QStringLiteral("Пятидневка")
                        : QStringLiteral("Сменный"),
                    work_day,
                    QStringLiteral("%1 мин").arg(value.break_minutes),
                    norm,
                    value.shift_cycle.empty()
                        ? QStringLiteral("—")
                        : QString::fromStdString(value.shift_cycle)});
        }
        fill_reference_table(schedule_templates_.table, rows);
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка загрузки шаблонов"), error);
    }
}

void MainWindow::add_schedule_template() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        return;
    }
    ScheduleTemplate value;
    if (!edit_schedule_template_dialog(this, value)) {
        return;
    }
    try {
        (void)create_schedule_template(database_, value);
        refresh_schedule_templates();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка добавления шаблона"), error);
    }
}

void MainWindow::edit_schedule_template() {
    const auto id = selected_id(schedule_templates_.table);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Шаблоны графиков"),
            QStringLiteral("Выберите шаблон."));
        return;
    }
    try {
        auto value = read_schedule_template(database_, *id);
        if (!value.has_value()) {
            throw std::runtime_error("schedule template not found");
        }
        if (edit_schedule_template_dialog(this, *value)) {
            update_schedule_template(database_, *value);
            refresh_schedule_templates();
        }
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка изменения шаблона"), error);
    }
}

void MainWindow::remove_schedule_template() {
    const auto id = selected_id(schedule_templates_.table);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Шаблоны графиков"),
            QStringLiteral("Выберите шаблон."));
        return;
    }
    if (QMessageBox::question(
            this,
            QStringLiteral("Удалить шаблон"),
            QStringLiteral("Удалить выбранный шаблон графика?")) !=
        QMessageBox::Yes) {
        return;
    }
    try {
        delete_schedule_template(database_, *id);
        refresh_schedule_templates();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка удаления шаблона"), error);
    }
}

void MainWindow::add_work_schedule() {
    if (!selected_org_id_.has_value()) {
        return;
    }
    std::vector<ScheduleTemplate> templates;
    try {
        templates = list_schedule_templates(database_);
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка загрузки шаблонов"), error);
        return;
    }

    WorkSchedule schedule;
    if (!edit_work_schedule_dialog(this, schedule, templates)) {
        return;
    }
    try {
        (void)create_work_schedule(database_, schedule);
        refresh_work_schedules();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка добавления графика"), error);
    }
}

void MainWindow::edit_work_schedule() {
    const auto id = selected_id(work_schedules_table_);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Графики работы"),
            QStringLiteral("Выберите график."));
        return;
    }
    try {
        auto schedule = read_work_schedule(database_, *id);
        if (!schedule.has_value()) {
            throw std::runtime_error("график не найден");
        }
        const std::vector<ScheduleTemplate> templates =
            list_schedule_templates(database_);
        if (edit_work_schedule_dialog(this, *schedule, templates)) {
            update_work_schedule(database_, *schedule);
            refresh_work_schedules();
        }
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка изменения графика"), error);
    }
}

void MainWindow::remove_work_schedule() {
    const auto id = selected_id(work_schedules_table_);
    if (!id.has_value()) {
        QMessageBox::information(
            this, QStringLiteral("Графики работы"),
            QStringLiteral("Выберите график."));
        return;
    }
    if (QMessageBox::question(
            this,
            QStringLiteral("Удалить график"),
            QStringLiteral("Удалить выбранный график?")) !=
        QMessageBox::Yes) {
        return;
    }
    try {
        delete_work_schedule(database_, *id);
        refresh_work_schedules();
    } catch (const std::exception& error) {
        show_reference_error(
            this, QStringLiteral("Ошибка удаления графика"), error);
    }
}


}
