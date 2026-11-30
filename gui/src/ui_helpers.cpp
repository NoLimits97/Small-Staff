#include "ui_helpers.hpp"

#include <QDateEdit>
#include <QHeaderView>
#include <QLabel>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

namespace mk::gui {

QDateEdit* create_date_edit(QWidget* parent) {
    auto* editor = new QDateEdit(parent);
    editor->setCalendarPopup(true);
    editor->setDisplayFormat(QStringLiteral("dd.MM.yyyy"));
    editor->setMinimumDate(QDate(1, 1, 1));
    editor->setMaximumDate(QDate(9999, 12, 31));
    editor->setDate(QDate::currentDate());
    return editor;
}

Date date_from_qdate(const QDate& value) {
    return Date(value.year(), value.month(), value.day());
}
QString department_name_or_placeholder(
    const std::vector<Department>& departments,
    int64_t id) {
    for (const Department& value : departments) {
        if (value.id == id) {
            return QString::fromStdString(value.name);
        }
    }
    return QStringLiteral("№%1").arg(id);
}

QString position_name_or_placeholder(
    const std::vector<Position>& positions,
    int64_t id) {
    for (const Position& value : positions) {
        if (value.id == id) {
            return QString::fromStdString(value.name);
        }
    }
    return QStringLiteral("№%1").arg(id);
}

QString employment_kind_name_or_placeholder(
    const std::vector<EmploymentKind>& kinds,
    int64_t id) {
    for (const EmploymentKind& value : kinds) {
        if (value.id == id) {
            return QString::fromStdString(value.name);
        }
    }
    return QStringLiteral("№%1").arg(id);
}

QString work_schedule_name_or_placeholder(
    const std::vector<WorkSchedule>& schedules,
    int64_t id) {
    for (const WorkSchedule& value : schedules) {
        if (value.id == id) {
            return QString::fromStdString(value.name);
        }
    }
    return QStringLiteral("№%1").arg(id);
}

QString preset_name_or_placeholder(
    const std::vector<PayrollPreset>& presets,
    const std::optional<int64_t>& id) {
    if (!id.has_value()) {
        return QStringLiteral("Без набора");
    }
    for (const PayrollPreset& value : presets) {
        if (value.id == *id) {
            return QString::fromStdString(value.name);
        }
    }
    return QStringLiteral("№%1").arg(*id);
}
QString format_clock(int32_t minutes) {
    return QStringLiteral("%1:%2")
        .arg(minutes / 60, 2, 10, QLatin1Char('0'))
        .arg(minutes % 60, 2, 10, QLatin1Char('0'));
}

int32_t clock_minutes(const QTime& time) {
    return static_cast<int32_t>(time.hour() * 60 + time.minute());
}

QTime time_from_minutes(int32_t minutes) {
    return QTime(minutes / 60, minutes % 60);
}
void setup_table(QTableWidget* table, const QStringList& headers) {
    table->setColumnCount(headers.size());
    table->setHorizontalHeaderLabels(headers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setDefaultAlignment(
        Qt::AlignLeft | Qt::AlignVCenter);
    table->horizontalHeader()->setStretchLastSection(false);
}
void setup_columns(
    QTableWidget* table,
    int stretch_column,
    bool sortable) {
    QHeaderView* header = table->horizontalHeader();
    header->setStretchLastSection(false);

    int minimum_width = 0;
    for (int column = 0; column < table->columnCount(); ++column) {
        if (column == stretch_column) {
            continue;
        }

        const QTableWidgetItem* item = table->horizontalHeaderItem(column);
        const int text_width = item == nullptr
            ? 0
            : header->fontMetrics().horizontalAdvance(item->text());
        const int sort_width = sortable
            ? header->style()->pixelMetric(
                QStyle::PM_HeaderMarkSize, nullptr, header)
            : 0;
        const int required_width = text_width + sort_width + 32;
        if (required_width > minimum_width) {
            minimum_width = required_width;
        }
    }
    header->setMinimumSectionSize(minimum_width);

    for (int column = 0; column < table->columnCount(); ++column) {
        header->setSectionResizeMode(
            column,
            column == stretch_column
                ? QHeaderView::Stretch
                : QHeaderView::ResizeToContents);
    }
}
QVBoxLayout* make_page_layout(QWidget* page) {
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 24, 32, 24);
    layout->setSpacing(14);
    return layout;
}

QVBoxLayout* make_subpage_layout(QWidget* page) {
    auto* layout = new QVBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(14);
    return layout;
}

void add_page_header(
    QVBoxLayout* layout,
    const QString& title,
    const QString& subtitle) {
    auto* title_label = new QLabel(title);
    title_label->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(title_label);

    if (!subtitle.isEmpty()) {
        auto* subtitle_label = new QLabel(subtitle);
        subtitle_label->setObjectName(QStringLiteral("pageSubtitle"));
        subtitle_label->setWordWrap(true);
        layout->addWidget(subtitle_label);
    }
}

}
