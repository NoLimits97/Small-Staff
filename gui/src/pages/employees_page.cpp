#include "main_window.hpp"

#include "dialogs/dialogs.hpp"
#include "employee_table_model.hpp"
#include "gui_format.hpp"
#include "mk/repositories.hpp"
#include "section_page.hpp"
#include "ui_helpers.hpp"

#include <QAbstractItemView>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>
#include <optional>
#include <utility>
#include <vector>

namespace mk::gui {

QWidget* MainWindow::create_employees_page() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("employees_tab"));
    page->setAutoFillBackground(true);
    auto* layout = make_page_layout(page);

    employees_status_label_ = new QLabel(page);
    employees_status_label_->setObjectName(QStringLiteral("pageStatus"));
    employees_status_label_->setWordWrap(true);
    layout->addWidget(employees_status_label_);

    auto* sections = new SectionPage(page);

    auto* list_page = new QWidget;
    auto* list_layout = make_subpage_layout(list_page);
    add_page_header(
        list_layout,
        QStringLiteral("Сотрудники"),
        QStringLiteral("Список сотрудников выбранной организации"));

    auto* employees_card = new QFrame(list_page);
    employees_card->setObjectName(QStringLiteral("infoCard"));
    auto* employees_card_layout = new QVBoxLayout(employees_card);
    employees_card_layout->setContentsMargins(16, 16, 16, 16);
    employees_card_layout->setSpacing(10);
    employees_model_ = new EmployeeTableModel(this);
    employees_proxy_ = new QSortFilterProxyModel(this);
    employees_proxy_->setSourceModel(employees_model_);
    employees_proxy_->setSortCaseSensitivity(Qt::CaseInsensitive);

    employees_table_ = new QTableView(employees_card);
    employees_table_->setObjectName(QStringLiteral("employees_table"));
    employees_table_->setModel(employees_proxy_);
    employees_table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    employees_table_->setSelectionMode(QAbstractItemView::SingleSelection);
    employees_table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    employees_table_->setAlternatingRowColors(true);
    employees_table_->setSortingEnabled(true);
    employees_table_->sortByColumn(
        EmployeeTableModel::FullName, Qt::AscendingOrder);

    QHeaderView* employees_header = employees_table_->horizontalHeader();
    employees_header->setDefaultAlignment(
        Qt::AlignLeft | Qt::AlignVCenter);
    employees_header->setStretchLastSection(false);
    employees_header->setSectionResizeMode(
        EmployeeTableModel::FullName, QHeaderView::Stretch);
    for (int column = EmployeeTableModel::PersonnelNumber;
         column < EmployeeTableModel::ColumnCount;
         ++column) {
        employees_header->setSectionResizeMode(
            column, QHeaderView::ResizeToContents);
    }
    employees_table_->verticalHeader()->setVisible(false);
    employees_card_layout->addWidget(employees_table_);
    auto* employees_buttons = new QHBoxLayout;
    add_employee_button_ =
        new QPushButton(QStringLiteral("Создать сотрудника"), employees_card);
    employee_card_button_ =
        new QPushButton(QStringLiteral("Открыть"), employees_card);
    refresh_employees_button_ =
        new QPushButton(QStringLiteral("Обновить"), employees_card);
    employees_buttons->addWidget(add_employee_button_);
    employees_buttons->addWidget(employee_card_button_);
    employees_buttons->addWidget(refresh_employees_button_);
    employees_buttons->addStretch();
    employees_card_layout->addLayout(employees_buttons);
    list_layout->addWidget(employees_card, 1);

    sections->add_page(
        QStringLiteral("Список сотрудников"), list_page);
    sections->add_page(
        QStringLiteral("Архив"),
        create_placeholder_content(
            QStringLiteral("Архив сотрудников"),
            QStringLiteral("Архив уволенных сотрудников и кадровых документов"),
            QStringLiteral(
                "Раздел будет добавлен в следующих этапах. "
                "Сейчас история кадровых событий доступна в карточке "
                "сотрудника.")));
    layout->addWidget(sections, 1);
    return page;
}
QWidget* MainWindow::create_placeholder_content(
    const QString& title,
    const QString& subtitle,
    const QString& message) {
    auto* page = new QWidget;
    auto* layout = make_subpage_layout(page);
    add_page_header(layout, title, subtitle);

    auto* card = new QFrame(page);
    card->setObjectName(QStringLiteral("infoCard"));
    auto* card_layout = new QVBoxLayout(card);
    card_layout->setContentsMargins(20, 18, 20, 18);
    auto* text = new QLabel(message, card);
    text->setObjectName(QStringLiteral("infoText"));
    text->setWordWrap(true);
    card_layout->addWidget(text);
    layout->addWidget(card);
    layout->addStretch();
    return page;
}
void MainWindow::update_employee_access() {
    const bool enabled = database_open_ && selected_org_id_.has_value();
    employees_table_->setEnabled(enabled);
    add_employee_button_->setEnabled(enabled);
    employee_card_button_->setEnabled(enabled);
    refresh_employees_button_->setEnabled(enabled);

    if (!enabled) {
        employees_model_->clear();
        employees_table_->clearSelection();
        employees_table_->setCurrentIndex(QModelIndex());
        employees_status_label_->setText(
            database_open_
                ? QStringLiteral("Выберите организацию")
                : QStringLiteral("Откройте базу данных"));
        employees_status_label_->show();
    }
}

void MainWindow::refresh_employees() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        update_employee_access();
        return;
    }

    try {
        const std::vector<Employee> employees =
            list_employees(database_, *selected_org_id_);
        const std::vector<Department> departments =
            list_departments(database_, *selected_org_id_);
        const std::vector<Position> positions =
            list_positions(database_);

        std::vector<EmployeeTableRow> rows;
        rows.reserve(employees.size());
        for (const Employee& employee : employees) {
            rows.push_back({
                employee.id,
                QString::fromStdString(employee.full_name),
                QString::fromStdString(employee.personnel_number),
                position_name_or_placeholder(
                    positions, employee.position_id),
                department_name_or_placeholder(
                    departments, employee.department_id),
                employee_status_text(employee)});
        }

        employees_model_->set_rows(std::move(rows));
        employees_table_->clearSelection();
        employees_table_->setCurrentIndex(QModelIndex());
        if (employees.empty()) {
            employees_status_label_->setText(
                QStringLiteral("В выбранной организации нет сотрудников"));
            employees_status_label_->show();
        } else {
            employees_status_label_->hide();
        }
    } catch (const std::exception& error) {
        employees_model_->clear();
        employees_table_->clearSelection();
        employees_table_->setCurrentIndex(QModelIndex());
        employees_status_label_->setText(
            QStringLiteral("Не удалось загрузить список сотрудников."));
        employees_status_label_->show();
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка загрузки сотрудников"),
            QStringLiteral("Не удалось загрузить список сотрудников.\n\n%1")
                .arg(QString::fromUtf8(error.what())));
    }
}

void MainWindow::add_employee() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        return;
    }

    int64_t created_id = 0;
    if (!create_employee_dialog(
            this, database_, *selected_org_id_, created_id)) {
        return;
    }

    refresh_employees();
    select_employee_row(created_id);
}

void MainWindow::open_employee_card() {
    const auto id = selected_employee_id();
    if (!id.has_value()) {
        QMessageBox::information(
            this,
            QStringLiteral("Сотрудники"),
            QStringLiteral("Выберите сотрудника."));
        return;
    }
    if (!database_open_ || !selected_org_id_.has_value()) {
        return;
    }

    employee_card_dialog(
        this,
        database_,
        *selected_org_id_,
        *id,
        [this]() { refresh_employees(); });
    select_employee_row(*id);
}

void MainWindow::select_employee_row(int64_t employee_id) {
    if (employees_model_ == nullptr || employees_proxy_ == nullptr) {
        return;
    }

    const int source_row = employees_model_->row_for_employee(employee_id);
    if (source_row < 0) {
        return;
    }

    const QModelIndex source_index =
        employees_model_->index(source_row, EmployeeTableModel::FullName);
    const QModelIndex proxy_index =
        employees_proxy_->mapFromSource(source_index);
    if (!proxy_index.isValid()) {
        return;
    }

    employees_table_->selectRow(proxy_index.row());
    employees_table_->setCurrentIndex(proxy_index);
    employees_table_->scrollTo(
        proxy_index, QAbstractItemView::PositionAtCenter);
}

std::optional<int64_t> MainWindow::selected_employee_id() const {
    const QModelIndex index = employees_table_->currentIndex();
    if (!index.isValid()) {
        return std::nullopt;
    }

    const QModelIndex source_index = employees_proxy_->mapToSource(index);
    if (!source_index.isValid()) {
        return std::nullopt;
    }

    const int64_t id = employees_model_->employee_id_at(source_index.row());
    if (id == 0) {
        return std::nullopt;
    }
    return id;
}

}
