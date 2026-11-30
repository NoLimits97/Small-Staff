#include "main_window.hpp"

#include "gui_format.hpp"
#include "mk/payroll_service.hpp"
#include "mk/repositories.hpp"
#include "payroll_table_model.hpp"
#include "section_page.hpp"
#include "ui_helpers.hpp"

#include <QAbstractItemView>
#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QSpinBox>
#include <QTableView>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>
#include <optional>
#include <utility>
#include <vector>

namespace mk::gui {

QWidget* MainWindow::create_calculation_page() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("calculation_tab"));
    page->setAutoFillBackground(true);
    auto* layout = make_page_layout(page);

    auto* sections = new SectionPage(page);

    auto* parameters_page = new QWidget;
    auto* parameters_layout =
        make_subpage_layout(parameters_page);
    add_page_header(
        parameters_layout,
        QStringLiteral("Параметры расчёта"),
        QStringLiteral(
            "Период, норма рабочего времени и данные табеля"));

    auto* controls = new QHBoxLayout;
    controls->setSpacing(10);
    controls->addWidget(
        new QLabel(QStringLiteral("Месяц:"), parameters_page));
    calculation_month_combo_ = new QComboBox(parameters_page);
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
        calculation_month_combo_->addItem(
            month_names[index], index + 1);
    }
    calculation_month_combo_->setCurrentIndex(
        QDate::currentDate().month() - 1);
    controls->addWidget(calculation_month_combo_);

    controls->addWidget(
        new QLabel(QStringLiteral("Год:"), parameters_page));
    calculation_year_spin_ = new QSpinBox(parameters_page);
    calculation_year_spin_->setRange(1900, 9999);
    calculation_year_spin_->setValue(QDate::currentDate().year());
    controls->addWidget(calculation_year_spin_);

    calculation_run_button_ = new QPushButton(
        QStringLiteral("Рассчитать"), parameters_page);
    calculation_run_button_->setObjectName(
        QStringLiteral("primaryButton"));
    controls->addWidget(calculation_run_button_);
    controls->addStretch();
    parameters_layout->addLayout(controls);

    calculation_org_label_ = new QLabel(parameters_page);
    calculation_org_label_->setWordWrap(true);
    parameters_layout->addWidget(calculation_org_label_);

    calculation_norm_label_ = new QLabel(parameters_page);
    calculation_norm_label_->setWordWrap(true);
    parameters_layout->addWidget(calculation_norm_label_);

    calculation_timesheet_label_ = new QLabel(parameters_page);
    calculation_timesheet_label_->setWordWrap(true);
    parameters_layout->addWidget(calculation_timesheet_label_);

    auto* settings_card = new QFrame(parameters_page);
    settings_card->setObjectName(QStringLiteral("infoCard"));
    auto* settings_layout = new QVBoxLayout(settings_card);
    settings_layout->setContentsMargins(16, 16, 16, 16);
    settings_layout->setSpacing(8);
    auto* settings_title =
        new QLabel(QStringLiteral("Настройки расчёта"), settings_card);
    settings_title->setObjectName(QStringLiteral("infoText"));
    settings_layout->addWidget(settings_title);
    calculation_settings_label_ = new QLabel(settings_card);
    calculation_settings_label_->setObjectName(
        QStringLiteral("infoText"));
    calculation_settings_label_->setWordWrap(true);
    settings_layout->addWidget(calculation_settings_label_);
    parameters_layout->addWidget(settings_card);

    calculation_status_label_ = new QLabel(parameters_page);
    calculation_status_label_->setObjectName(
        QStringLiteral("pageStatus"));
    calculation_status_label_->setWordWrap(true);
    parameters_layout->addWidget(calculation_status_label_);
    parameters_layout->addStretch();

    auto* results_page = new QWidget;
    auto* results_layout = make_subpage_layout(results_page);
    add_page_header(
        results_layout,
        QStringLiteral("Результаты расчёта"),
        QStringLiteral(
            "Сотрудники, отработанное время и суммы за период"));

    calculation_results_status_label_ =
        new QLabel(results_page);
    calculation_results_status_label_->setObjectName(
        QStringLiteral("pageStatus"));
    calculation_results_status_label_->setWordWrap(true);
    results_layout->addWidget(calculation_results_status_label_);

    auto* results_card = new QFrame(results_page);
    results_card->setObjectName(QStringLiteral("infoCard"));
    auto* results_card_layout = new QVBoxLayout(results_card);
    results_card_layout->setContentsMargins(16, 16, 16, 16);
    results_card_layout->setSpacing(10);

    calculation_model_ = new PayrollTableModel(this);
    calculation_proxy_ = new QSortFilterProxyModel(this);
    calculation_proxy_->setSourceModel(calculation_model_);
    calculation_proxy_->setSortCaseSensitivity(Qt::CaseInsensitive);
    calculation_proxy_->setSortRole(Qt::UserRole);

    calculation_table_ = new QTableView(results_card);
    calculation_table_->setObjectName(
        QStringLiteral("calculation_table"));
    calculation_table_->setModel(calculation_proxy_);
    calculation_table_->setSelectionBehavior(
        QAbstractItemView::SelectRows);
    calculation_table_->setSelectionMode(
        QAbstractItemView::SingleSelection);
    calculation_table_->setEditTriggers(
        QAbstractItemView::NoEditTriggers);
    calculation_table_->setAlternatingRowColors(true);
    calculation_table_->setWordWrap(false);
    calculation_table_->setSortingEnabled(true);
    calculation_table_->sortByColumn(
        PayrollTableModel::FullName, Qt::AscendingOrder);
    calculation_table_->verticalHeader()->setVisible(false);

    QHeaderView* calculation_header =
        calculation_table_->horizontalHeader();
    calculation_header->setDefaultAlignment(
        Qt::AlignLeft | Qt::AlignVCenter);
    calculation_header->setStretchLastSection(false);
    calculation_header->setSectionResizeMode(
        PayrollTableModel::FullName, QHeaderView::Stretch);
    calculation_header->setSectionResizeMode(
        PayrollTableModel::Position, QHeaderView::Stretch);
    for (int column = PayrollTableModel::WorkedHours;
         column < PayrollTableModel::ColumnCount;
         ++column) {
        calculation_header->setSectionResizeMode(
            column, QHeaderView::ResizeToContents);
    }
    results_card_layout->addWidget(calculation_table_);

    auto* results_buttons = new QHBoxLayout;
    calculation_refresh_button_ = new QPushButton(
        QStringLiteral("Обновить"), results_card);
    calculation_save_button_ = new QPushButton(
        QStringLiteral("Сохранить расчёт"), results_card);
    calculation_save_button_->setEnabled(false);
    results_buttons->addWidget(calculation_refresh_button_);
    results_buttons->addWidget(calculation_save_button_);
    results_buttons->addStretch();
    results_card_layout->addLayout(results_buttons);
    results_layout->addWidget(results_card, 1);

    connect(
        calculation_run_button_,
        &QPushButton::clicked,
        this,
        [this]() { run_calculation(); });
    connect(
        calculation_refresh_button_,
        &QPushButton::clicked,
        this,
        [this]() { run_calculation(); });
    connect(
        calculation_save_button_,
        &QPushButton::clicked,
        this,
        [this]() { save_calculation_result(); });
    connect(
        calculation_month_combo_,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        this,
        [this](int) {
            refresh_calculation_parameters();
            clear_calculation_results(QStringLiteral(
                "Период изменён. Нажмите «Рассчитать»."));
        });
    connect(
        calculation_year_spin_,
        QOverload<int>::of(&QSpinBox::valueChanged),
        this,
        [this](int) {
            refresh_calculation_parameters();
            clear_calculation_results(QStringLiteral(
                "Период изменён. Нажмите «Рассчитать»."));
        });

    sections->add_page(
        QStringLiteral("Параметры расчёта"), parameters_page);
    sections->add_page(
        QStringLiteral("Результаты"), results_page);
    layout->addWidget(sections, 1);
    update_calculation_access();
    return page;
}
void MainWindow::update_calculation_access() {
    if (calculation_table_ == nullptr ||
        calculation_model_ == nullptr) {
        return;
    }

    const bool enabled =
        database_open_ && selected_org_id_.has_value();
    calculation_month_combo_->setEnabled(enabled);
    calculation_year_spin_->setEnabled(enabled);
    calculation_run_button_->setEnabled(enabled);
    calculation_refresh_button_->setEnabled(enabled);
    calculation_table_->setEnabled(enabled);
    calculation_save_button_->setEnabled(false);
    calculation_model_->clear();
    payroll_report_.reset();

    if (!enabled) {
        calculation_org_label_->setText(
            database_open_
                ? QStringLiteral("Организация: не выбрана")
                : QStringLiteral(
                    "Организация: база данных не открыта"));
        calculation_norm_label_->setText(
            QStringLiteral(
                "Норма рабочего времени: не определена."));
        calculation_timesheet_label_->setText(
            QStringLiteral("Табель за период: не проверен."));
        calculation_settings_label_->setText(
            QStringLiteral(
                "Откройте базу данных и выберите организацию, "
                "чтобы увидеть настройки расчёта."));

        const QString message = database_open_
            ? QStringLiteral("Выберите организацию")
            : QStringLiteral("Откройте базу данных");
        calculation_status_label_->setText(message);
        calculation_status_label_->show();
        calculation_results_status_label_->setText(message);
        calculation_results_status_label_->show();
        return;
    }

    refresh_calculation_parameters();
    const QString message = QStringLiteral(
        "Нажмите «Рассчитать», чтобы получить результаты "
        "за выбранный период.");
    calculation_status_label_->setText(message);
    calculation_status_label_->show();
    calculation_results_status_label_->setText(message);
    calculation_results_status_label_->show();
}

void MainWindow::refresh_calculation_parameters() {
    if (!database_open_ ||
        !selected_org_id_.has_value() ||
        calculation_norm_label_ == nullptr) {
        return;
    }

    const int month =
        calculation_month_combo_->currentData().toInt();
    const int year = calculation_year_spin_->value();

    try {
        const QString organization =
            organization_combo_ != nullptr &&
                organization_combo_->currentIndex() > 0
            ? organization_combo_->currentText()
            : QStringLiteral("не выбрана");
        calculation_org_label_->setText(
            QStringLiteral("Организация: %1").arg(organization));

        const std::vector<PayrollNormInfo> norms =
            payroll_norms(
                database_, *selected_org_id_, year, month);
        if (norms.empty()) {
            calculation_norm_label_->setText(
                QStringLiteral(
                    "Норма рабочего времени: не определена — "
                    "у сотрудников не указан график работы."));
        } else {
            QStringList lines;
            for (const PayrollNormInfo& norm : norms) {
                lines << QStringLiteral(
                    "%1 — %2 раб. дн., %3 (сотрудников: %4)")
                    .arg(
                        QString::fromStdString(norm.schedule_name))
                    .arg(norm.working_days)
                    .arg(format_minutes(norm.norm_minutes))
                    .arg(norm.employee_count);
            }
            calculation_norm_label_->setText(
                QStringLiteral("Норма рабочего времени:\n%1")
                    .arg(lines.join(QStringLiteral("\n"))));
        }

        const bool has_timesheet = payroll_has_timesheet(
            database_, *selected_org_id_, year, month);
        calculation_timesheet_label_->setText(
            has_timesheet
                ? QStringLiteral("Табель за период: заполнен.")
                : QStringLiteral(
                    "Табель за период: не заполнен. "
                    "Без табеля суммы не рассчитываются."));

        QStringList settings;
        const std::vector<PayrollPreset> presets =
            list_payroll_presets(database_);
        const std::vector<CalcItem> items =
            list_calc_items(database_);

        if (presets.empty()) {
            settings << QStringLiteral(
                "Наборы начислений не настроены.");
        }
        for (const PayrollPreset& preset : presets) {
            settings << QStringLiteral("Набор: %1 (%2)")
                .arg(
                    QString::fromStdString(preset.name),
                    QString::fromStdString(preset.code));
        }

        if (items.empty()) {
            settings << QStringLiteral(
                "Начисления не настроены — суммы не рассчитываются.");
        }
        for (const CalcItem& item : items) {
            settings << QStringLiteral(
                "Начисление: %1 (%2), формула: %3")
                .arg(
                    QString::fromStdString(item.name),
                    QString::fromStdString(item.code),
                    QString::fromStdString(item.formula));
        }

        settings << QStringLiteral(
            "Налоги, удержания и премии не настроены в базе "
            "и не рассчитываются.");
        calculation_settings_label_->setText(
            settings.join(QStringLiteral("\n")));
    } catch (const std::exception& error) {
        calculation_norm_label_->setText(
            QStringLiteral("Норма рабочего времени: не определена."));
        calculation_timesheet_label_->setText(
            QStringLiteral("Табель за период: не проверен."));
        calculation_settings_label_->setText(
            QStringLiteral("Настройки расчёта недоступны."));
        calculation_status_label_->setText(
            QStringLiteral(
                "Не удалось прочитать параметры расчёта: %1")
                .arg(QString::fromUtf8(error.what())));
        calculation_status_label_->show();
    }
}

void MainWindow::clear_calculation_results(
    const QString& message) {
    payroll_report_.reset();
    if (calculation_model_ != nullptr) {
        calculation_model_->clear();
    }
    if (calculation_save_button_ != nullptr) {
        calculation_save_button_->setEnabled(false);
    }
    if (calculation_results_status_label_ != nullptr) {
        calculation_results_status_label_->setText(message);
        calculation_results_status_label_->show();
    }
    if (calculation_status_label_ != nullptr) {
        calculation_status_label_->setText(message);
        calculation_status_label_->show();
    }
}

void MainWindow::run_calculation() {
    if (!database_open_ ||
        !selected_org_id_.has_value() ||
        calculation_model_ == nullptr) {
        update_calculation_access();
        return;
    }

    const int month =
        calculation_month_combo_->currentData().toInt();
    const int year = calculation_year_spin_->value();
    const QString period = QStringLiteral("%1 %2")
        .arg(calculation_month_combo_->currentText())
        .arg(year);

    try {
        const PayrollReport report = run_payroll(
            database_, *selected_org_id_, year, month);

        std::vector<PayrollTableRow> rows;
        rows.reserve(report.rows.size());
        int calculated = 0;

        for (const PayrollRow& value : report.rows) {
            PayrollTableRow row;
            row.employee_id = value.employee_id;
            row.full_name =
                QString::fromStdString(value.full_name);
            row.position =
                QString::fromStdString(value.position_name);
            row.worked_minutes = value.worked_minutes;
            row.worked_days = value.worked_days;
            row.calculated = value.calculated;
            row.accrual_cents = value.accrual.cents;
            row.deductions_cents = value.deductions.cents;
            row.net_cents = value.net.cents;
            row.status = format_calc_status(value.status);

            QStringList reasons;
            for (const std::string& reason : value.reasons) {
                reasons << QString::fromStdString(reason);
            }
            row.reasons = reasons.join(QStringLiteral("\n"));

            if (value.calculated) {
                ++calculated;
            }
            rows.push_back(std::move(row));
        }

        calculation_model_->set_rows(std::move(rows));
        payroll_report_ = report;
        calculation_save_button_->setEnabled(calculated > 0);

        QString status;
        if (report.rows.empty()) {
            status = QStringLiteral(
                "В выбранной организации нет сотрудников.");
        } else if (!report.has_timesheet) {
            status = QStringLiteral(
                "Табель за %1 не заполнен — суммы не рассчитаны. "
                "Заполните табель и повторите расчёт.")
                .arg(period);
        } else if (calculated == 0) {
            status = QStringLiteral(
                "Ни один сотрудник не рассчитан. Причина указана "
                "в колонке «Статус»; наведите курсор на строку, "
                "чтобы увидеть подробности.");
        } else {
            status = QStringLiteral(
                "Рассчитано сотрудников: %1 из %2 за %3.")
                .arg(calculated)
                .arg(report.rows.size())
                .arg(period);
        }

        for (const std::string& warning : report.warnings) {
            status += QStringLiteral("\n%1")
                .arg(QString::fromStdString(warning));
        }

        calculation_status_label_->setText(status);
        calculation_status_label_->show();
        calculation_results_status_label_->setText(status);
        calculation_results_status_label_->show();
    } catch (const std::exception& error) {
        clear_calculation_results(QStringLiteral(
            "Расчёт не выполнен."));
        calculation_status_label_->setText(
            QStringLiteral("Расчёт не выполнен: %1")
                .arg(QString::fromUtf8(error.what())));
        calculation_status_label_->show();
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка расчёта"),
            QString::fromUtf8(error.what()));
    }
}

void MainWindow::save_calculation_result() {
    if (!payroll_report_.has_value()) {
        QMessageBox::warning(
            this,
            QStringLiteral("Сохранение расчёта"),
            QStringLiteral("Сначала выполните расчёт."));
        return;
    }
    if (calculation_model_->calculated_row_count() == 0) {
        QMessageBox::warning(
            this,
            QStringLiteral("Сохранение расчёта"),
            QStringLiteral(
                "Нет рассчитанных сотрудников для сохранения."));
        return;
    }

    const QString period = QStringLiteral("%1 %2")
        .arg(calculation_month_combo_->currentText())
        .arg(calculation_year_spin_->value());

    try {
        save_payroll(database_, *payroll_report_);
        const QString message = QStringLiteral(
            "Расчёт за %1 сохранён. Повторное сохранение "
            "заменит результат за этот период.")
            .arg(period);
        calculation_status_label_->setText(message);
        calculation_status_label_->show();
        calculation_results_status_label_->setText(message);
        calculation_results_status_label_->show();
    } catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            QStringLiteral("Ошибка сохранения расчёта"),
            QString::fromUtf8(error.what()));
    }
}


}
