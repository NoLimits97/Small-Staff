#include "main_window.hpp"

#include "section_page.hpp"
#include "ui_helpers.hpp"

#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QVBoxLayout>
#include <QWidget>

namespace mk::gui {

QWidget* MainWindow::create_organization_page() {
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("organization_tab"));
    page->setAutoFillBackground(true);
    auto* layout = make_page_layout(page);

    auto* sections = new SectionPage(page);
    sections->add_page(
        QStringLiteral("Реквизиты"),
        create_organization_details_page());
    sections->add_page(
        QStringLiteral("База данных"),
        create_database_settings_page());
    layout->addWidget(sections, 1);
    return page;
}

QWidget* MainWindow::create_organization_details_page() {
    auto* page = new QWidget;
    auto* layout = make_subpage_layout(page);
    add_page_header(
        layout,
        QStringLiteral("Организация"),
        QStringLiteral("Выбор и редактирование реквизитов организации"));

    organization_status_label_ = new QLabel(page);
    organization_status_label_->setObjectName(QStringLiteral("pageStatus"));
    organization_status_label_->setWordWrap(true);
    layout->addWidget(organization_status_label_);

    auto* card = new QFrame(page);
    card->setObjectName(QStringLiteral("infoCard"));
    auto* card_layout = new QVBoxLayout(card);
    card_layout->setContentsMargins(20, 18, 20, 18);
    card_layout->setSpacing(12);

    auto* form = new QFormLayout;
    organization_combo_ = new QComboBox(card);
    organization_name_edit_ = new QLineEdit(card);
    organization_name_edit_->setObjectName(
        QStringLiteral("organization_name_edit"));
    organization_inn_edit_ = new QLineEdit(card);
    organization_kpp_edit_ = new QLineEdit(card);
    organization_combo_->setMinimumWidth(0);
    organization_name_edit_->setMinimumWidth(0);
    organization_inn_edit_->setMinimumWidth(0);
    organization_kpp_edit_->setMinimumWidth(0);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->addRow(QStringLiteral("Организация:"), organization_combo_);
    form->addRow(QStringLiteral("Название:"), organization_name_edit_);
    form->addRow(QStringLiteral("ИНН:"), organization_inn_edit_);
    form->addRow(QStringLiteral("КПП:"), organization_kpp_edit_);
    card_layout->addLayout(form);

    auto* organization_buttons = new QHBoxLayout;
    create_organization_button_ =
        new QPushButton(QStringLiteral("Создать организацию"), card);
    save_organization_button_ =
        new QPushButton(QStringLiteral("Сохранить организацию"), card);
    save_organization_button_->setObjectName(
        QStringLiteral("primaryButton"));
    organization_buttons->addWidget(create_organization_button_);
    organization_buttons->addWidget(save_organization_button_);
    organization_buttons->addStretch();
    card_layout->addLayout(organization_buttons);

    layout->addWidget(card);
    layout->addStretch();
    return page;
}

QWidget* MainWindow::create_database_settings_page() {
    auto* page = new QWidget;
    auto* layout = make_subpage_layout(page);
    add_page_header(
        layout,
        QStringLiteral("База данных"),
        QStringLiteral("Создание и подключение файла SQLite"));

    auto* card = new QFrame(page);
    card->setObjectName(QStringLiteral("infoCard"));
    auto* card_layout = new QVBoxLayout(card);
    card_layout->setContentsMargins(20, 18, 20, 18);
    card_layout->setSpacing(12);

    auto* database_buttons = new QHBoxLayout;
    auto* create_database_button =
        new QPushButton(QStringLiteral("Создать файл БД"), card);
    auto* open_database_button =
        new QPushButton(QStringLiteral("Открыть файл БД"), card);
    database_buttons->addWidget(create_database_button);
    database_buttons->addWidget(open_database_button);
    database_buttons->addStretch();
    card_layout->addLayout(database_buttons);

    database_path_label_ =
        new QLabel(QStringLiteral("Файл БД не открыт"), card);
    database_path_label_->setObjectName(QStringLiteral("database_path_label"));
    database_path_label_->setWordWrap(true);
    database_path_label_->setSizePolicy(
        QSizePolicy::Ignored, QSizePolicy::Preferred);
    card_layout->addWidget(database_path_label_);

    layout->addWidget(card);
    layout->addStretch();

    connect(create_database_button, &QPushButton::clicked,
            this, [this]() { create_database(); });
    connect(open_database_button, &QPushButton::clicked,
            this, [this]() { open_database(); });
    return page;
}

}
