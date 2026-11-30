#include "dialogs.hpp"

#include "gui_format.hpp"

#include "mk/schedule_template.hpp"
#include "ui_helpers.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTimeEdit>
#include <QVBoxLayout>
#include <QWidget>

#include <exception>

namespace mk::gui {

bool edit_position_dialog(QWidget* parent, Position& position) {
    QDialog dialog(parent);
    dialog.setWindowTitle(
        position.id == 0
            ? QStringLiteral("Добавить должность")
            : QStringLiteral("Изменить должность"));

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    auto* name = new QLineEdit(&dialog);
    name->setText(QString::fromStdString(position.name));
    form->addRow(QStringLiteral("Название:"), name);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (name->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Должность"),
                QStringLiteral("Введите название должности."));
            return;
        }
        dialog.accept();
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    position.name = name->text().trimmed().toStdString();
    return true;
}
bool edit_work_schedule_dialog(
    QWidget* parent,
    WorkSchedule& schedule,
    const std::vector<ScheduleTemplate>& templates) {
    QDialog dialog(parent);
    dialog.setWindowTitle(
        schedule.id == 0
            ? QStringLiteral("Добавить график")
            : QStringLiteral("Изменить график"));

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;

    auto* template_combo = new QComboBox(&dialog);
    template_combo->addItem(
        QStringLiteral("Без шаблона"), QVariant());
    for (const ScheduleTemplate& value : templates) {
        template_combo->addItem(
            QString::fromStdString(value.name),
            QVariant::fromValue(
                static_cast<qlonglong>(value.id)));
    }
    form->addRow(QStringLiteral("Шаблон:"), template_combo);

    auto* name = new QLineEdit(&dialog);
    name->setText(QString::fromStdString(schedule.name));
    form->addRow(QStringLiteral("Название:"), name);

    auto* kind = new QComboBox(&dialog);
    kind->addItem(
        QStringLiteral("Пятидневка"),
        static_cast<int>(ScheduleKind::FiveDay));
    kind->addItem(
        QStringLiteral("Сменный"),
        static_cast<int>(ScheduleKind::Shift));
    const int kind_index = kind->findData(static_cast<int>(schedule.kind));
    if (kind_index >= 0) {
        kind->setCurrentIndex(kind_index);
    }
    form->addRow(QStringLiteral("Тип:"), kind);

    auto* minutes = new QSpinBox(&dialog);
    minutes->setRange(1, 1440);
    minutes->setValue(
        schedule.normative_minutes_per_day > 0
            ? schedule.normative_minutes_per_day
            : 480);
    form->addRow(QStringLiteral("Норма, минут в день:"), minutes);

    auto* cycle = new QLineEdit(&dialog);
    cycle->setText(QString::fromStdString(schedule.shift_cycle));
    cycle->setPlaceholderText(QStringLiteral("Например, WWRR"));
    form->addRow(QStringLiteral("Цикл W/R:"), cycle);

    auto* anchor = new QDateEdit(&dialog);
    anchor->setCalendarPopup(true);
    anchor->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    anchor->setMinimumDate(QDate(1, 1, 1));
    anchor->setMaximumDate(QDate(9999, 12, 31));
    if (schedule.anchor_date.has_value()) {
        anchor->setDate(QDate(
            schedule.anchor_date->year(),
            schedule.anchor_date->month(),
            schedule.anchor_date->day()));
    } else {
        anchor->setDate(QDate::currentDate());
    }
    form->addRow(QStringLiteral("Опорная дата:"), anchor);
    layout->addLayout(form);

    const auto update_shift_fields = [=]() {
        const bool shift =
            kind->currentData().toInt() ==
            static_cast<int>(ScheduleKind::Shift);
        cycle->setEnabled(shift);
        anchor->setEnabled(shift);
    };
    QObject::connect(
        kind,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        &dialog,
        [=](int) { update_shift_fields(); });
    update_shift_fields();

    const auto apply_template = [&](int index) {
        const int64_t template_id =
            template_combo->itemData(index).toLongLong();
        if (template_id == 0) {
            return;
        }
        const ScheduleTemplate* chosen = nullptr;
        for (const ScheduleTemplate& value : templates) {
            if (value.id == template_id) {
                chosen = &value;
                break;
            }
        }
        if (chosen == nullptr) {
            return;
        }

        if (name->text().trimmed().isEmpty()) {
            name->setText(QString::fromStdString(chosen->name));
        }
        const int chosen_kind =
            kind->findData(static_cast<int>(chosen->kind));
        if (chosen_kind >= 0) {
            kind->setCurrentIndex(chosen_kind);
        }
        try {
            minutes->setValue(template_norm_minutes(*chosen));
        } catch (const std::exception&) {
        }
        if (chosen->kind == ScheduleKind::Shift) {
            cycle->setText(
                QString::fromStdString(chosen->shift_cycle));
        } else {
            cycle->clear();
        }
        update_shift_fields();
    };
    QObject::connect(
        template_combo,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        &dialog,
        [&](int index) { apply_template(index); });

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (name->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("График"),
                QStringLiteral("Введите название графика."));
            return;
        }

        if (kind->currentData().toInt() ==
            static_cast<int>(ScheduleKind::Shift)) {
            const QString value = cycle->text().trimmed();
            if (value.isEmpty() ||
                value.contains(QChar::fromLatin1(' '))) {
                QMessageBox::warning(
                    &dialog,
                    QStringLiteral("График"),
                    QStringLiteral("Введите непустой цикл из W и R."));
                return;
            }
            for (const QChar character : value) {
                if (character != QLatin1Char('W') &&
                    character != QLatin1Char('R')) {
                    QMessageBox::warning(
                        &dialog,
                        QStringLiteral("График"),
                        QStringLiteral("Цикл может содержать только W и R."));
                    return;
                }
            }
        }
        dialog.accept();
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    schedule.name = name->text().trimmed().toStdString();
    schedule.kind = static_cast<ScheduleKind>(kind->currentData().toInt());
    schedule.normative_minutes_per_day = minutes->value();
    if (schedule.kind == ScheduleKind::Shift) {
        schedule.shift_cycle = cycle->text().trimmed().toStdString();
        const QDate date = anchor->date();
        schedule.anchor_date = Date(
            date.year(), date.month(), date.day());
    } else {
        schedule.shift_cycle.clear();
        schedule.anchor_date.reset();
    }
    return true;
}
bool edit_department_dialog(QWidget* parent, Department& department) {
    QDialog dialog(parent);
    dialog.setWindowTitle(
        department.id == 0
            ? QStringLiteral("Добавить подразделение")
            : QStringLiteral("Изменить подразделение"));

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    auto* name = new QLineEdit(&dialog);
    name->setText(QString::fromStdString(department.name));
    form->addRow(QStringLiteral("Название:"), name);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (name->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Подразделение"),
                QStringLiteral("Введите название подразделения."));
            return;
        }
        dialog.accept();
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    department.name = name->text().trimmed().toStdString();
    return true;
}
bool edit_employment_kind_dialog(
    QWidget* parent,
    EmploymentKind& kind) {
    QDialog dialog(parent);
    dialog.setWindowTitle(
        kind.id == 0
            ? QStringLiteral("Добавить вид занятости")
            : QStringLiteral("Изменить вид занятости"));

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    auto* code = new QLineEdit(&dialog);
    code->setText(QString::fromStdString(kind.code));
    code->setPlaceholderText(QStringLiteral("main"));
    form->addRow(QStringLiteral("Код:"), code);
    auto* name = new QLineEdit(&dialog);
    name->setText(QString::fromStdString(kind.name));
    form->addRow(QStringLiteral("Название:"), name);
    layout->addLayout(form);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (code->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Вид занятости"),
                QStringLiteral("Введите код вида занятости."));
            return;
        }
        if (name->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Вид занятости"),
                QStringLiteral("Введите название вида занятости."));
            return;
        }
        dialog.accept();
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    kind.code = code->text().trimmed().toStdString();
    kind.name = name->text().trimmed().toStdString();
    return true;
}
bool edit_absence_kind_dialog(
    QWidget* parent,
    AbsenceKind& kind) {
    QDialog dialog(parent);
    dialog.setWindowTitle(
        kind.id == 0
            ? QStringLiteral("Добавить вид отсутствия")
            : QStringLiteral("Изменить вид отсутствия"));

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;
    auto* code = new QLineEdit(&dialog);
    code->setText(QString::fromStdString(kind.code));
    code->setPlaceholderText(QStringLiteral("sick"));
    form->addRow(QStringLiteral("Код:"), code);
    auto* name = new QLineEdit(&dialog);
    name->setText(QString::fromStdString(kind.name));
    form->addRow(QStringLiteral("Название:"), name);
    layout->addLayout(form);

    auto* paid = new QCheckBox(
        QStringLiteral("Оплачиваемое отсутствие"), &dialog);
    paid->setChecked(kind.paid);
    layout->addWidget(paid);

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (code->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Вид отсутствия"),
                QStringLiteral("Введите код вида отсутствия."));
            return;
        }
        if (name->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Вид отсутствия"),
                QStringLiteral("Введите название вида отсутствия."));
            return;
        }
        dialog.accept();
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    kind.code = code->text().trimmed().toStdString();
    kind.name = name->text().trimmed().toStdString();
    kind.paid = paid->isChecked();
    return true;
}
bool edit_schedule_template_dialog(
    QWidget* parent,
    ScheduleTemplate& value) {
    QDialog dialog(parent);
    dialog.setWindowTitle(
        value.id == 0
            ? QStringLiteral("Добавить шаблон графика")
            : QStringLiteral("Изменить шаблон графика"));

    auto* layout = new QVBoxLayout(&dialog);
    auto* form = new QFormLayout;

    auto* name = new QLineEdit(&dialog);
    name->setText(QString::fromStdString(value.name));
    form->addRow(QStringLiteral("Название:"), name);

    auto* kind = new QComboBox(&dialog);
    kind->addItem(
        QStringLiteral("Пятидневка 5/2"),
        static_cast<int>(ScheduleKind::FiveDay));
    kind->addItem(
        QStringLiteral("Сменный"),
        static_cast<int>(ScheduleKind::Shift));
    const int kind_index =
        kind->findData(static_cast<int>(value.kind));
    if (kind_index >= 0) {
        kind->setCurrentIndex(kind_index);
    }
    form->addRow(QStringLiteral("Тип:"), kind);

    auto* start = new QTimeEdit(&dialog);
    start->setDisplayFormat(QStringLiteral("HH:mm"));
    start->setTime(time_from_minutes(value.start_minutes));
    form->addRow(QStringLiteral("Начало рабочего дня:"), start);

    auto* end = new QTimeEdit(&dialog);
    end->setDisplayFormat(QStringLiteral("HH:mm"));
    end->setTime(time_from_minutes(value.end_minutes));
    form->addRow(QStringLiteral("Конец рабочего дня:"), end);

    auto* break_minutes = new QSpinBox(&dialog);
    break_minutes->setRange(0, 8 * 60);
    break_minutes->setSuffix(QStringLiteral(" мин"));
    break_minutes->setValue(value.break_minutes);
    form->addRow(QStringLiteral("Обед:"), break_minutes);

    auto* norm_label = new QLabel(&dialog);
    norm_label->setObjectName(QStringLiteral("infoValue"));
    form->addRow(QStringLiteral("Норма в день:"), norm_label);

    auto* cycle = new QLineEdit(&dialog);
    cycle->setText(QString::fromStdString(value.shift_cycle));
    cycle->setPlaceholderText(QStringLiteral("Например, WWRR"));
    form->addRow(QStringLiteral("Цикл W/R:"), cycle);

    layout->addLayout(form);

    const auto build = [&]() {
        ScheduleTemplate preview;
        preview.kind = static_cast<ScheduleKind>(
            kind->currentData().toInt());
        preview.start_minutes = clock_minutes(start->time());
        preview.end_minutes = clock_minutes(end->time());
        preview.break_minutes = break_minutes->value();
        preview.shift_cycle = cycle->text().trimmed().toStdString();
        return preview;
    };

    const auto update_fields = [&]() {
        const bool shift =
            kind->currentData().toInt() ==
            static_cast<int>(ScheduleKind::Shift);
        cycle->setEnabled(shift);

        try {
            norm_label->setText(
                format_minutes(template_norm_minutes(build())));
        } catch (const std::exception&) {
            norm_label->setText(QStringLiteral("—"));
        }
    };

    QObject::connect(
        kind,
        QOverload<int>::of(&QComboBox::currentIndexChanged),
        &dialog,
        [&](int) { update_fields(); });
    QObject::connect(
        start,
        &QTimeEdit::timeChanged,
        &dialog,
        [&](const QTime&) { update_fields(); });
    QObject::connect(
        end,
        &QTimeEdit::timeChanged,
        &dialog,
        [&](const QTime&) { update_fields(); });
    QObject::connect(
        break_minutes,
        QOverload<int>::of(&QSpinBox::valueChanged),
        &dialog,
        [&](int) { update_fields(); });
    QObject::connect(
        cycle,
        &QLineEdit::textChanged,
        &dialog,
        [&](const QString&) { update_fields(); });
    update_fields();

    auto* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {
        if (name->text().trimmed().isEmpty()) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Шаблон графика"),
                QStringLiteral("Введите название шаблона."));
            return;
        }
        try {
            validate_schedule_template(build());
        } catch (const std::exception&) {
            QMessageBox::warning(
                &dialog,
                QStringLiteral("Шаблон графика"),
                QStringLiteral(
                    "Проверьте рабочий день: конец должен быть позже "
                    "начала, обед — короче рабочего дня, а цикл "
                    "сменного графика — состоять только из W и R."));
            return;
        }
        dialog.accept();
    });
    QObject::connect(
        buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    value.name = name->text().trimmed().toStdString();
    value.kind =
        static_cast<ScheduleKind>(kind->currentData().toInt());
    value.start_minutes = clock_minutes(start->time());
    value.end_minutes = clock_minutes(end->time());
    value.break_minutes = break_minutes->value();
    if (value.kind == ScheduleKind::Shift) {
        value.shift_cycle = cycle->text().trimmed().toStdString();
    } else {
        value.shift_cycle.clear();
    }
    return true;
}

}
