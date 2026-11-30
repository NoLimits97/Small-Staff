#include "main_window.hpp"

#include "mk/repositories.hpp"
#include "section_page.hpp"
#include "timesheet_table_model.hpp"
#include "ui_helpers.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStyledItemDelegate>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>
#include <utility>
#include <vector>

namespace mk::gui {

namespace {

class TimesheetHoursDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    QWidget* createEditor(
        QWidget* parent,
        const QStyleOptionViewItem&,
        const QModelIndex&) const override {
        auto* editor = new QLineEdit(parent);
        editor->setPlaceholderText(QStringLiteral("8:00"));
        editor->setAlignment(Qt::AlignRight);
        return editor;
    }

    void setEditorData(
        QWidget* editor,
        const QModelIndex& index) const override {
        auto* line = qobject_cast<QLineEdit*>(editor);
        if (line == nullptr) {
            QStyledItemDelegate::setEditorData(editor, index);
            return;
        }
        line->setText(index.data(Qt::EditRole).toString());
        line->selectAll();
    }

    void setModelData(
        QWidget* editor,
        QAbstractItemModel* model,
        const QModelIndex& index) const override {
        auto* line = qobject_cast<QLineEdit*>(editor);
        if (line == nullptr) {
            QStyledItemDelegate::setModelData(
                editor, model, index);
            return;
        }

        int32_t minutes = 0;
        QString error;
        if (!TimesheetTableModel::parse_hours(
                line->text(), minutes, error)) {
            QMessageBox::warning(
                qobject_cast<QWidget*>(parent()),
                QStringLiteral("Некорректное количество часов"),
                error);
            return;
        }
        if (!model->setData(
                index,
                static_cast<int>(minutes),
                Qt::EditRole)) {
            QMessageBox::warning(
                qobject_cast<QWidget*>(parent()),
                QStringLiteral("Некорректное количество часов"),
                QStringLiteral(
                    "Часы можно вводить только для рабочего дня "
                    "с одной записью учёта времени."));
        }
    }
};


}

QWidget* MainWindow::create_timesheet_page() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("time_tab"));
    page->setAutoFillBackground(true);
    auto* layout = make_page_layout(page);

    auto* sections = new SectionPage(page);

    auto* month_page = new QWidget;
    auto* month_layout = make_subpage_layout(month_page);
    add_page_header(
        month_layout,
        QStringLiteral("Табель за месяц"),
        QStringLiteral(
            "Рабочие дни по графику и фактически отработанное время"));

    auto* controls = new QHBoxLayout;
    controls->setSpacing(10);
    controls->addWidget(
        new QLabel(QStringLiteral("Месяц:"), month_page));
    timesheet_month_combo_ = new QComboBox(month_page);
    const QStringList month_names = {
        QStringLiteral("Январь"),
        QStringLiteral("Февраль"),
        QStringLiteral("Март"),
        QStringLiteral("Апрель"),
        QStringLiteral("Май"),
        QStringLiteral("Июнь"),
        QStringLiteral("Июль"),
        QStringLiteral("Август"),
        QStringLiteral("Сентябрь"),
        QStringLiteral("Октябрь"),
        QStringLiteral("Ноябрь"),
        QStringLiteral("Декабрь")};
    for (int index = 0; index < month_names.size(); ++index) {
        timesheet_month_combo_->addItem(
            month_names[index], index + 1);
    }
    controls->addWidget(timesheet_month_combo_);

    controls->addWidget(
        new QLabel(QStringLiteral("Год:"), month_page));
    timesheet_year_spin_ = new QSpinBox(month_page);
    timesheet_year_spin_->setRange(1900, 9999);
    timesheet_year_spin_->setValue(QDate::currentDate().year());
    timesheet_month_combo_->setCurrentIndex(
        QDate::currentDate().month() - 1);
    controls->addWidget(timesheet_year_spin_);

    timesheet_build_button_ = new QPushButton(
        QStringLiteral("Сформировать"), month_page);
    timesheet_build_button_->setObjectName(
        QStringLiteral("primaryButton"));
    timesheet_fill_button_ = new QPushButton(
        QStringLiteral("Заполнить по графику"), month_page);
    timesheet_save_button_ = new QPushButton(
        QStringLiteral("Сохранить"), month_page);
    timesheet_save_button_->setEnabled(false);
    controls->addWidget(timesheet_build_button_);
    controls->addWidget(timesheet_fill_button_);
    controls->addWidget(timesheet_save_button_);
    controls->addStretch();
    month_layout->addLayout(controls);

    timesheet_status_label_ = new QLabel(month_page);
    timesheet_status_label_->setObjectName(
        QStringLiteral("pageStatus"));
    timesheet_status_label_->setWordWrap(true);
    month_layout->addWidget(timesheet_status_label_);

    auto* card = new QFrame(month_page);
    card->setObjectName(QStringLiteral("infoCard"));
    auto* card_layout = new QVBoxLayout(card);
    card_layout->setContentsMargins(16, 16, 16, 16);
    card_layout->setSpacing(10);

    timesheet_model_ = new TimesheetTableModel(this);
    timesheet_table_ = new QTableView(card);
    timesheet_table_->setObjectName(
        QStringLiteral("timesheet_table"));
    timesheet_table_->setModel(timesheet_model_);
    timesheet_table_->setItemDelegate(
        new TimesheetHoursDelegate(timesheet_table_));
    timesheet_table_->setSelectionBehavior(
        QAbstractItemView::SelectItems);
    timesheet_table_->setSelectionMode(
        QAbstractItemView::SingleSelection);
    timesheet_table_->setEditTriggers(
        QAbstractItemView::DoubleClicked |
        QAbstractItemView::SelectedClicked |
        QAbstractItemView::EditKeyPressed);
    timesheet_table_->setAlternatingRowColors(true);
    timesheet_table_->setWordWrap(false);
    timesheet_table_->setHorizontalScrollMode(
        QAbstractItemView::ScrollPerPixel);
    timesheet_table_->setVerticalScrollMode(
        QAbstractItemView::ScrollPerPixel);
    timesheet_table_->verticalHeader()->setVisible(false);

    QHeaderView* header =
        timesheet_table_->horizontalHeader();
    header->setDefaultAlignment(
        Qt::AlignHCenter | Qt::AlignVCenter);
    header->setStretchLastSection(false);
    header->setMinimumSectionSize(36);
    card_layout->addWidget(timesheet_table_);
    month_layout->addWidget(card, 1);

    connect(
        timesheet_build_button_,
        &QPushButton::clicked,
        this,
        [this]() {
            if (!database_open_ ||
                !selected_org_id_.has_value()) {
                update_timesheet_access();
                return;
            }
            if (timesheet_model_->has_unsaved_changes()) {
                const auto answer = QMessageBox::warning(
                    this,
                    QStringLiteral("Несохранённые изменения"),
                    QStringLiteral(
                        "Сохранить изменения табеля?"),
                    QMessageBox::Save |
                        QMessageBox::Discard |
                        QMessageBox::Cancel,
                    QMessageBox::Cancel);
                if (answer == QMessageBox::Cancel) {
                    return;
                }
                if (answer == QMessageBox::Save) {
                    save_timesheet();
                    return;
                }
            }
            refresh_timesheet();
        });
    connect(
        timesheet_save_button_,
        &QPushButton::clicked,
        this,
        [this]() { save_timesheet(); });
    connect(
        timesheet_fill_button_,
        &QPushButton::clicked,
        this,
        [this]() { fill_timesheet_by_schedule(); });
    connect(
        timesheet_model_,
        &QAbstractItemModel::dataChanged,
        this,
        [this]() {
            timesheet_save_button_->setEnabled(
                timesheet_model_->has_unsaved_changes());
        });

    sections->add_page(
        QStringLiteral("Табель за месяц"), month_page);
    layout->addWidget(sections, 1);
    update_timesheet_access();
    return page;
}
void MainWindow::configure_timesheet_columns() {
    if (timesheet_table_ == nullptr ||
        timesheet_model_ == nullptr) {
        return;
    }

    QHeaderView* header =
        timesheet_table_->horizontalHeader();
    header->setSectionResizeMode(QHeaderView::Interactive);
    timesheet_table_->setColumnWidth(
        TimesheetTableModel::FullName, 220);
    timesheet_table_->setColumnWidth(
        TimesheetTableModel::PersonnelNumber, 110);
    timesheet_table_->setColumnWidth(
        TimesheetTableModel::Position, 150);
    for (int day = 1;
         day <= timesheet_model_->day_count();
         ++day) {
        timesheet_table_->setColumnWidth(
            timesheet_model_->day_column(day), 50);
    }
    for (int column = 0;
         column < TimesheetTableModel::TotalColumnCount;
         ++column) {
        const bool hours =
            column == TimesheetTableModel::WorkedHours ||
            column == TimesheetTableModel::MissedHours;
        timesheet_table_->setColumnWidth(
            timesheet_model_->total_column(
                static_cast<TimesheetTableModel::TotalColumn>(
                    column)),
            hours ? 100 : 88);
    }
}

void MainWindow::update_timesheet_access() {
    if (timesheet_table_ == nullptr ||
        timesheet_model_ == nullptr) {
        return;
    }

    const bool enabled =
        database_open_ && selected_org_id_.has_value();
    timesheet_month_combo_->setEnabled(enabled);
    timesheet_year_spin_->setEnabled(enabled);
    timesheet_build_button_->setEnabled(enabled);
    timesheet_fill_button_->setEnabled(
        enabled && timesheet_model_ != nullptr &&
        timesheet_model_->rowCount() > 0);
    timesheet_table_->setEnabled(enabled);
    timesheet_save_button_->setEnabled(
        enabled && timesheet_model_->has_unsaved_changes());

    if (!enabled) {
        timesheet_model_->clear();
        configure_timesheet_columns();
        timesheet_status_label_->setText(
            database_open_
                ? QStringLiteral("Выберите организацию")
                : QStringLiteral("Откройте базу данных"));
        timesheet_status_label_->show();
    }
}

void MainWindow::refresh_timesheet() {
    if (timesheet_model_ == nullptr) {
        return;
    }
    if (!database_open_ || !selected_org_id_.has_value()) {
        update_timesheet_access();
        return;
    }
    update_timesheet_access();

    const int month =
        timesheet_month_combo_->currentData().toInt();
    const int year = timesheet_year_spin_->value();
    const QString month_name =
        timesheet_month_combo_->currentText();

    try {
        const Date from(year, month, 1);
        const Date to(
            year,
            month,
            Date::days_in_month(year, month));

        const std::vector<Employee> employees =
            list_employees(database_, *selected_org_id_);
        const std::vector<Position> positions =
            list_positions(database_);
        const std::vector<WorkSchedule> schedules =
            list_work_schedules(database_);
        const std::vector<AbsenceKind> absence_kinds =
            list_absence_kinds(database_);

        std::vector<TimesheetEmployeeSource> sources;
        sources.reserve(employees.size());
        for (const Employee& employee : employees) {
            TimesheetEmployeeSource source;
            source.employee = employee;
            source.position_name = position_name_or_placeholder(
                positions, employee.position_id);
            source.time_facts = list_time_facts(
                database_, employee.id, from, to);
            sources.push_back(std::move(source));
        }

        timesheet_model_->set_data(
            year,
            month,
            std::move(sources),
            schedules,
            absence_kinds);
        configure_timesheet_columns();
        timesheet_fill_button_->setEnabled(
            timesheet_model_->rowCount() > 0);

        if (employees.empty()) {
            timesheet_status_label_->setText(
                QStringLiteral(
                    "В выбранной организации нет сотрудников."));
        } else {
            QString status = QStringLiteral(
                "Табель сформирован: %1 %2.")
                .arg(month_name)
                .arg(year);
            const QStringList warnings =
                timesheet_model_->warnings();
            if (!warnings.isEmpty()) {
                status += QStringLiteral(
                    "\nГрафик не удалось построить: %1")
                    .arg(warnings.join(QStringLiteral("; ")));
            }
            timesheet_status_label_->setText(status);
        }
        timesheet_status_label_->setWordWrap(true);
        timesheet_status_label_->show();
        timesheet_save_button_->setEnabled(false);
    } catch (const std::exception& error) {
        timesheet_model_->clear();
        configure_timesheet_columns();
        timesheet_fill_button_->setEnabled(false);
        timesheet_status_label_->setText(
            QStringLiteral(
                "Не удалось сформировать табель."));
        timesheet_status_label_->show();
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка формирования табеля"),
            QString::fromUtf8(error.what()));
    }
}

bool MainWindow::save_timesheet() {
    if (!database_open_ ||
        !selected_org_id_.has_value() ||
        timesheet_model_ == nullptr) {
        return false;
    }

    const std::vector<TimesheetPendingChange> changes =
        timesheet_model_->pending_changes();
    if (changes.empty()) {
        return true;
    }

    try {
        database_.transaction();
        try {
            for (const TimesheetPendingChange& change : changes) {
                TimeFact fact;
                fact.employee_id = change.employee_id;
                fact.date = change.date;
                fact.worked_minutes = change.worked_minutes;
                fact.absence_kind_id =
                    change.absence_kind_id;
                if (change.time_fact_id != 0) {
                    update_time_fact(
                        database_,
                        change.time_fact_id,
                        fact);
                } else {
                    create_time_fact(database_, fact);
                }
            }
            database_.commit();
        } catch (...) {
            database_.rollback();
            throw;
        }
    } catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка сохранения табеля"),
            QStringLiteral(
                "Не удалось сохранить изменения табеля.\n\n%1")
                .arg(QString::fromUtf8(error.what())));
        return false;
    }

    refresh_timesheet();
    timesheet_status_label_->setText(
        QStringLiteral("Изменения табеля сохранены."));
    timesheet_save_button_->setEnabled(false);
    return true;
}

void MainWindow::fill_timesheet_by_schedule() {
    if (!database_open_ ||
        !selected_org_id_.has_value() ||
        timesheet_model_ == nullptr) {
        return;
    }

    const int filled = timesheet_model_->fill_by_schedule();
    timesheet_save_button_->setEnabled(
        timesheet_model_->has_unsaved_changes());

    if (filled == 0) {
        timesheet_status_label_->setText(QStringLiteral(
            "Заполнять нечего: в рабочих днях уже есть часы."));
    } else {
        timesheet_status_label_->setText(QStringLiteral(
            "Часы проставлены по графику. Нажмите «Сохранить», "
            "чтобы записать их в табель."));
    }
    timesheet_status_label_->show();
}

}
