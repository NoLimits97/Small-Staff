#include "main_window.hpp"

#include "mk/org_details.hpp"
#include "mk/repositories.hpp"
#include "navigation_sidebar.hpp"
#include "timesheet_table_model.hpp"
#include "ui_helpers.hpp"
#include "workspace_tabs.hpp"

#include <QCloseEvent>
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVariant>
#include <QWidget>

#include <exception>
#include <optional>
#include <stdexcept>
#include <utility>

namespace mk::gui {

namespace {

QString section_title(SectionId section) {
    switch (section) {
    case SectionId::Organization:
        return QStringLiteral("Организация");
    case SectionId::References:
        return QStringLiteral("Справочники");
    case SectionId::Employees:
        return QStringLiteral("Сотрудники");
    case SectionId::Timesheet:
        return QStringLiteral("Табель");
    case SectionId::Calculation:
        return QStringLiteral("Расчёт");
    }
    return QString();
}

}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("Малые кадры"));
    resize(1280, 800);

    organization_page_ = create_organization_page();
    references_page_ = create_references_page();
    employees_page_ = create_employees_page();
    timesheet_page_ = create_timesheet_page();
    calculation_page_ = create_calculation_page();

    auto* central = new QWidget(this);
    auto* root_layout = new QHBoxLayout(central);
    root_layout->setContentsMargins(0, 0, 0, 0);
    root_layout->setSpacing(0);

    sidebar_ = new NavigationSidebar(central);
    workspace_tabs_ = new WorkspaceTabs(central);
    root_layout->addWidget(sidebar_);
    root_layout->addWidget(workspace_tabs_, 1);
    setCentralWidget(central);

    workspace_tabs_->add_page(
        static_cast<int>(SectionId::Organization), organization_page_);
    workspace_tabs_->add_page(
        static_cast<int>(SectionId::References), references_page_);
    workspace_tabs_->add_page(
        static_cast<int>(SectionId::Employees), employees_page_);
    workspace_tabs_->add_page(
        static_cast<int>(SectionId::Timesheet), timesheet_page_);
    workspace_tabs_->add_page(
        static_cast<int>(SectionId::Calculation), calculation_page_);

    workspace_tabs_->set_current_changed_handler([this](int section_id) {
        if (sidebar_ != nullptr) {
            sidebar_->set_active_section(section_id);
        }
        update_navigation_state();
        if (section_id == static_cast<int>(SectionId::Timesheet) &&
            database_open_ &&
            selected_org_id_.has_value() &&
            timesheet_model_ != nullptr &&
            !timesheet_model_->has_unsaved_changes()) {
            refresh_timesheet();
        }
        if (section_id == static_cast<int>(SectionId::Calculation) &&
            database_open_ &&
            selected_org_id_.has_value()) {
            refresh_calculation_parameters();
        }
    });
    sidebar_->set_on_section_selected([this](int section_id) {
        open_section(static_cast<SectionId>(section_id));
    });

    open_section(SectionId::Organization);
    clear_database_view();

    connect(create_organization_button_, &QPushButton::clicked,
            this, [this]() { create_organization(); });
    connect(save_organization_button_, &QPushButton::clicked,
            this, [this]() { save_organization(); });
    connect(
        organization_combo_,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        this,
        [this](int index) { select_organization(index); });

    connect(add_position_button_, &QPushButton::clicked,
            this, [this]() { add_position(); });
    connect(edit_position_button_, &QPushButton::clicked,
            this, [this]() { edit_position(); });
    connect(remove_position_button_, &QPushButton::clicked,
            this, [this]() { remove_position(); });
    connect(refresh_positions_button_, &QPushButton::clicked,
            this, [this]() { refresh_positions(); });
    connect(add_work_schedule_button_, &QPushButton::clicked,
            this, [this]() { add_work_schedule(); });
    connect(edit_work_schedule_button_, &QPushButton::clicked,
            this, [this]() { edit_work_schedule(); });
    connect(remove_work_schedule_button_, &QPushButton::clicked,
            this, [this]() { remove_work_schedule(); });
    connect(refresh_work_schedules_button_, &QPushButton::clicked,
            this, [this]() { refresh_work_schedules(); });
    connect(add_employee_button_, &QPushButton::clicked,
            this, [this]() { add_employee(); });
    connect(employee_card_button_, &QPushButton::clicked,
            this, [this]() { open_employee_card(); });
    connect(refresh_employees_button_, &QPushButton::clicked,
            this, [this]() { refresh_employees(); });
    connect(employees_table_, &QTableView::doubleClicked,
            this, [this](const QModelIndex&) { open_employee_card(); });
}
void MainWindow::open_section(SectionId section) {
    if (workspace_tabs_ == nullptr) {
        return;
    }
    workspace_tabs_->open_section(
        static_cast<int>(section),
        section_title(section),
        section != SectionId::Organization);
}

void MainWindow::update_navigation_state() {
    if (sidebar_ == nullptr) {
        return;
    }

    const bool has_organization =
        database_open_ && selected_org_id_.has_value();
    sidebar_->set_section_enabled(
        static_cast<int>(SectionId::Timesheet), has_organization);
    sidebar_->set_section_enabled(
        static_cast<int>(SectionId::Calculation), has_organization);

    if (database_open_ && !database_path_.isEmpty()) {
        sidebar_->set_database_status(
            QStringLiteral("БД: %1")
                .arg(QFileInfo(database_path_).fileName()),
            database_path_);
    } else {
        sidebar_->set_database_status(
            QStringLiteral("База данных не открыта"));
    }
}

void MainWindow::refresh_organization_status() {
    if (organization_status_label_ == nullptr) {
        return;
    }

    if (!database_open_) {
        organization_status_label_->setText(
            QStringLiteral(
                "Откройте базу данных в подразделе «База данных»."));
        organization_status_label_->show();
    } else if (!selected_org_id_.has_value()) {
        organization_status_label_->setText(
            QStringLiteral(
                "Выберите существующую организацию или создайте новую."));
        organization_status_label_->show();
    } else {
        organization_status_label_->hide();
    }
}
void MainWindow::update_reference_access() {
    const bool enabled = database_open_ && selected_org_id_.has_value();
    if (!database_open_) {
        references_status_label_->setText(
            QStringLiteral("Откройте базу данных"));
        references_status_label_->show();
    } else if (!selected_org_id_.has_value()) {
        references_status_label_->setText(
            QStringLiteral("Выберите организацию"));
        references_status_label_->show();
    } else {
        references_status_label_->hide();
    }

    set_reference_enabled(departments_, enabled);
    set_reference_enabled(employment_kinds_, enabled);
    set_reference_enabled(absence_kinds_, enabled);
    set_reference_enabled(schedule_templates_, enabled);
    positions_table_->setEnabled(enabled);
    work_schedules_table_->setEnabled(enabled);
    add_position_button_->setEnabled(enabled);
    edit_position_button_->setEnabled(enabled);
    remove_position_button_->setEnabled(enabled);
    refresh_positions_button_->setEnabled(enabled);
    add_work_schedule_button_->setEnabled(enabled);
    edit_work_schedule_button_->setEnabled(enabled);
    remove_work_schedule_button_->setEnabled(enabled);
    refresh_work_schedules_button_->setEnabled(enabled);
    if (!enabled) {
        positions_table_->setRowCount(0);
        work_schedules_table_->setRowCount(0);
    }
}

void MainWindow::set_reference_enabled(
    const ReferenceWidgets& widgets,
    bool enabled) {
    if (widgets.table == nullptr) {
        return;
    }
    widgets.table->setEnabled(enabled);
    widgets.add_button->setEnabled(enabled);
    widgets.edit_button->setEnabled(enabled);
    widgets.remove_button->setEnabled(enabled);
    widgets.refresh_button->setEnabled(enabled);
    if (!enabled) {
        widgets.table->setRowCount(0);
    }
}
void MainWindow::clear_database_view() {
    database_open_ = false;
    selected_org_id_.reset();
    database_path_.clear();
    saved_name_.clear();
    saved_inn_.clear();
    saved_kpp_.clear();

    const QSignalBlocker blocker(organization_combo_);
    organization_combo_->clear();
    organization_combo_->addItem(QStringLiteral("Выберите организацию"));
    organization_combo_->setEnabled(false);
    organization_name_edit_->clear();
    organization_name_edit_->setEnabled(false);
    organization_inn_edit_->clear();
    organization_inn_edit_->setEnabled(false);
    organization_kpp_edit_->clear();
    organization_kpp_edit_->setEnabled(false);
    create_organization_button_->setEnabled(false);
    save_organization_button_->setEnabled(false);
    database_path_label_->setText(QStringLiteral("Файл БД не открыт"));
    database_path_label_->setToolTip(QString());
    update_reference_access();
    update_employee_access();
    update_timesheet_access();
    update_calculation_access();
    refresh_organization_status();
    update_navigation_state();
}

void MainWindow::reload_organizations(std::optional<int64_t> selected_id) {
    const std::vector<Org> organizations = list_orgs(database_);

    const QSignalBlocker blocker(organization_combo_);
    organization_combo_->clear();
    organization_combo_->addItem(QStringLiteral("Выберите организацию"));

    for (const Org& organization : organizations) {
        organization_combo_->addItem(
            QString::fromStdString(organization.name),
            QVariant::fromValue(static_cast<qlonglong>(organization.id)));
    }

    selected_org_id_.reset();
    saved_name_.clear();
    saved_inn_.clear();
    saved_kpp_.clear();
    organization_name_edit_->clear();
    organization_name_edit_->setEnabled(false);
    organization_inn_edit_->clear();
    organization_inn_edit_->setEnabled(false);
    organization_kpp_edit_->clear();
    organization_kpp_edit_->setEnabled(false);
    save_organization_button_->setEnabled(false);
    organization_combo_->setEnabled(true);
    create_organization_button_->setEnabled(true);
    update_reference_access();
    update_employee_access();
    update_timesheet_access();
    update_calculation_access();
    refresh_organization_status();
    update_navigation_state();

    if (selected_id.has_value()) {
        const int index = organization_combo_->findData(
            QVariant::fromValue(static_cast<qlonglong>(*selected_id)));
        if (index > 0) {
            const auto organization = read_org(database_, *selected_id);
            if (!organization.has_value()) {
                throw std::runtime_error("organization not found");
            }
            const auto details = read_org_details(database_, *selected_id);

            organization_combo_->setCurrentIndex(index);
            selected_org_id_ = selected_id;
            saved_name_ = QString::fromStdString(organization->name);
            saved_inn_ = details.has_value()
                ? QString::fromStdString(details->inn) : QString();
            saved_kpp_ = details.has_value()
                ? QString::fromStdString(details->kpp) : QString();
            organization_name_edit_->setText(saved_name_);
            organization_inn_edit_->setText(saved_inn_);
            organization_kpp_edit_->setText(saved_kpp_);
            organization_name_edit_->setEnabled(true);
            organization_inn_edit_->setEnabled(true);
            organization_kpp_edit_->setEnabled(true);
            save_organization_button_->setEnabled(true);
            update_reference_access();
            update_employee_access();
            refresh_departments();
            refresh_employment_kinds();
            refresh_absence_kinds();
            refresh_schedule_templates();
            refresh_positions();
            refresh_work_schedules();
            refresh_employees();
            refresh_timesheet();
            update_calculation_access();
            refresh_organization_status();
            update_navigation_state();
        }
    }
}

bool MainWindow::save_organization() {
    if (!database_open_ || !selected_org_id_.has_value()) {
        return false;
    }

    const QString name = organization_name_edit_->text().trimmed();
    if (name.isEmpty()) {
        QMessageBox::warning(
            this,
            QStringLiteral("Организация"),
            QStringLiteral("Введите название организации."));
        return false;
    }

    const QString inn = organization_inn_edit_->text().trimmed();
    const QString kpp = organization_kpp_edit_->text().trimmed();

    try {
        const auto organization = read_org(database_, *selected_org_id_);
        if (!organization.has_value()) {
            throw std::runtime_error("organization not found");
        }

        Org updated = *organization;
        updated.name = name.toStdString();
        update_org_with_details(
            database_,
            updated,
            {*selected_org_id_, inn.toStdString(), kpp.toStdString()});

        saved_name_ = name;
        saved_inn_ = inn;
        saved_kpp_ = kpp;
        organization_name_edit_->setText(name);
        organization_inn_edit_->setText(inn);
        organization_kpp_edit_->setText(kpp);
        organization_combo_->setItemText(
            organization_combo_->currentIndex(), name);
        return true;
    } catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка сохранения организации"),
            QString::fromUtf8(error.what()));
        return false;
    }
}

bool MainWindow::confirm_unsaved_changes() {
    if (timesheet_model_ != nullptr &&
        timesheet_model_->has_unsaved_changes()) {
        const auto timesheet_answer = QMessageBox::warning(
            this,
            QStringLiteral("Несохранённые изменения"),
            QStringLiteral("Сохранить изменения табеля?"),
            QMessageBox::Save |
                QMessageBox::Discard |
                QMessageBox::Cancel,
            QMessageBox::Cancel);
        if (timesheet_answer == QMessageBox::Cancel) {
            return false;
        }
        if (timesheet_answer == QMessageBox::Save &&
            !save_timesheet()) {
            return false;
        }
    }

    if (!selected_org_id_.has_value() ||
        (organization_name_edit_->text() == saved_name_ &&
         organization_inn_edit_->text() == saved_inn_ &&
         organization_kpp_edit_->text() == saved_kpp_)) {
        return true;
    }

    const auto answer = QMessageBox::warning(
        this,
        QStringLiteral("Несохранённые изменения"),
        QStringLiteral("Сохранить изменения организации?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Cancel);

    if (answer == QMessageBox::Cancel) {
        return false;
    }
    if (answer == QMessageBox::Save) {
        return save_organization();
    }
    return true;
}

void MainWindow::create_database() {
    const QString path = QFileDialog::getSaveFileName(
        this,
        QStringLiteral("Создать файл БД"),
        QString(),
        QStringLiteral("База данных SQLite (*.sqlite *.db);;Все файлы (*)"));
    if (path.isEmpty()) {
        return;
    }
    if (QFileInfo::exists(path)) {
        QMessageBox::warning(
            this,
            QStringLiteral("Создание файла БД"),
            QStringLiteral(
                "Файл уже существует. Используйте «Открыть файл БД», "
                "чтобы не изменять существующие данные."));
        return;
    }
    if (!confirm_unsaved_changes()) {
        return;
    }

    try {
        database_.create_new(path);
        database_open_ = true;
        database_path_ = path;
        reload_organizations();
        database_path_label_->setText(
            QStringLiteral("Файл БД: %1").arg(path));
        database_path_label_->setToolTip(path);
        update_navigation_state();
    } catch (const std::exception& error) {
        database_.close();
        clear_database_view();
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка создания файла БД"),
            QString::fromUtf8(error.what()));
    }
}

void MainWindow::open_database() {
    const QString path = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Открыть файл БД"),
        QString(),
        QStringLiteral("База данных SQLite (*.sqlite *.db);;Все файлы (*)"));
    if (path.isEmpty()) {
        return;
    }
    if (!QFileInfo(path).isFile()) {
        QMessageBox::warning(
            this,
            QStringLiteral("Открытие файла БД"),
            QStringLiteral("Выбранный файл не существует."));
        return;
    }
    if (!confirm_unsaved_changes()) {
        return;
    }

    try {
        database_.open(path);
        database_open_ = true;
        database_path_ = path;
        reload_organizations();
        database_path_label_->setText(
            QStringLiteral("Файл БД: %1").arg(path));
        database_path_label_->setToolTip(path);
        update_navigation_state();
    } catch (const std::exception& error) {
        database_.close();
        clear_database_view();
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка открытия файла БД"),
            QString::fromUtf8(error.what()));
    }
}

void MainWindow::create_organization() {
    if (!database_open_ || !confirm_unsaved_changes()) {
        return;
    }

    bool accepted = false;
    const QString name = QInputDialog::getText(
        this,
        QStringLiteral("Создать организацию"),
        QStringLiteral("Название:"),
        QLineEdit::Normal,
        QString(),
        &accepted).trimmed();
    if (!accepted) {
        return;
    }
    if (name.isEmpty()) {
        QMessageBox::warning(
            this,
            QStringLiteral("Организация"),
            QStringLiteral("Введите название организации."));
        return;
    }

    try {
        const int64_t id = create_org_with_details(
            database_, {0, name.toStdString()}, {});
        try {
            (void)create_department(
                database_, {0, id, "Основное подразделение"});
        } catch (...) {
            try {
                delete_org(database_, id);
            } catch (...) {
            }
            throw;
        }
        reload_organizations(id);
    } catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка создания организации"),
            QString::fromUtf8(error.what()));
    }
}

void MainWindow::select_organization(int index) {
    const std::optional<int64_t> previous_id = selected_org_id_;
    if (!confirm_unsaved_changes()) {
        const QSignalBlocker blocker(organization_combo_);
        organization_combo_->setCurrentIndex(
            previous_id.has_value()
                ? organization_combo_->findData(
                    QVariant::fromValue(
                        static_cast<qlonglong>(*previous_id)))
                : 0);
        return;
    }

    if (index <= 0) {
        selected_org_id_.reset();
        saved_name_.clear();
        saved_inn_.clear();
        saved_kpp_.clear();
        organization_name_edit_->clear();
        organization_name_edit_->setEnabled(false);
        organization_inn_edit_->clear();
        organization_inn_edit_->setEnabled(false);
        organization_kpp_edit_->clear();
        organization_kpp_edit_->setEnabled(false);
        save_organization_button_->setEnabled(false);
        update_reference_access();
        update_employee_access();
        update_timesheet_access();
        update_calculation_access();
        refresh_organization_status();
        update_navigation_state();
        return;
    }

    const int64_t id = organization_combo_->itemData(index).toLongLong();
    try {
        const auto organization = read_org(database_, id);
        if (!organization.has_value()) {
            throw std::runtime_error("organization not found");
        }
        const auto details = read_org_details(database_, id);

        selected_org_id_ = id;
        saved_name_ = QString::fromStdString(organization->name);
        saved_inn_ = details.has_value()
            ? QString::fromStdString(details->inn) : QString();
        saved_kpp_ = details.has_value()
            ? QString::fromStdString(details->kpp) : QString();
        organization_name_edit_->setText(saved_name_);
        organization_inn_edit_->setText(saved_inn_);
        organization_kpp_edit_->setText(saved_kpp_);
        organization_name_edit_->setEnabled(true);
        organization_inn_edit_->setEnabled(true);
        organization_kpp_edit_->setEnabled(true);
        save_organization_button_->setEnabled(true);
        update_reference_access();
        update_employee_access();
        refresh_departments();
        refresh_employment_kinds();
        refresh_absence_kinds();
        refresh_schedule_templates();
        refresh_positions();
        refresh_work_schedules();
        refresh_employees();
        refresh_timesheet();
        update_calculation_access();
        refresh_organization_status();
        update_navigation_state();
    } catch (const std::exception& error) {
        const QSignalBlocker blocker(organization_combo_);
        organization_combo_->setCurrentIndex(
            previous_id.has_value()
                ? organization_combo_->findData(
                    QVariant::fromValue(
                        static_cast<qlonglong>(*previous_id)))
                : 0);
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка чтения организации"),
            QString::fromUtf8(error.what()));
    }
}

void MainWindow::closeEvent(QCloseEvent* event) {
    if (confirm_unsaved_changes()) {
        event->accept();
    } else {
        event->ignore();
    }
}

}

