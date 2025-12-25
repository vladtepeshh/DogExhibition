#ifndef THEMES_H
#define THEMES_H

#include <QString>
#include <QColor>

enum class ThemeType {
    Light,
    Dark
};

struct Theme {
    QString name;
    ThemeType type;

    // Основные цвета
    QColor background;
    QColor backgroundAlt;
    QColor foreground;
    QColor foregroundMuted;

    // Таблица
    QColor tableBackground;
    QColor tableHeader;
    QColor tableHeaderText;
    QColor tableRowAlt;
    QColor tableBorder;
    QColor tableGridline;  // Добавлено для линий сетки
    QColor tableSelection;

    // Кнопки
    QColor buttonPrimary;
    QColor buttonPrimaryHover;
    QColor buttonPrimaryText;
    QColor buttonSecondary;
    QColor buttonSecondaryHover;
    QColor buttonSecondaryText;
    QColor buttonDanger;
    QColor buttonDangerHover;

    // Акценты для наград
    QColor awardsMax;
    QColor awardsMin;
    QColor awardsZero;

    // Статусы
    QColor success;
    QColor warning;
    QColor error;

    // Границы и тени
    QColor border;
    QColor shadow;
};

class ThemeManager {
public:
    static Theme lightTheme() {
        Theme t;
        t. name = "Light";
        t.type = ThemeType::Light;

        // Основные цвета
        t. background = QColor("#FFFFFF");
        t.backgroundAlt = QColor("#F8F9FA");
        t.foreground = QColor("#1A1A2E");
        t.foregroundMuted = QColor("#6B7280");

        // Таблица
        t.tableBackground = QColor("#FFFFFF");
        t.tableHeader = QColor("#F3F4F6");
        t.tableHeaderText = QColor("#374151");
        t.tableRowAlt = QColor("#F9FAFB");
        t.tableBorder = QColor("#E5E7EB");
        t.tableGridline = QColor("#E5E7EB");  // Видимые линии сетки
        t.tableSelection = QColor("#DBEAFE");

        // Кнопки
        t.buttonPrimary = QColor("#60A5FA");
        t.buttonPrimaryHover = QColor("#3B82F6");
        t.buttonPrimaryText = QColor("#FFFFFF");
        t.buttonSecondary = QColor("#F3F4F6");
        t.buttonSecondaryHover = QColor("#E5E7EB");
        t.buttonSecondaryText = QColor("#374151");
        t.buttonDanger = QColor("#FEE2E2");
        t.buttonDangerHover = QColor("#FECACA");

        // Акценты для наград
        t.awardsMax = QColor("#10B981");
        t.awardsMin = QColor("#FBBF24");
        t.awardsZero = QColor("#9CA3AF");

        // Статусы
        t.success = QColor("#DEF7EC");
        t.warning = QColor("#FEF3C7");
        t.error = QColor("#FEE2E2");

        // Границы
        t.border = QColor("#E5E7EB");
        t.shadow = QColor(0, 0, 0, 25);

        return t;
    }

    static Theme darkTheme() {
        Theme t;
        t.name = "Dark";
        t. type = ThemeType::Dark;

        // Основные цвета
        t.background = QColor("#1F2937");
        t.backgroundAlt = QColor("#111827");
        t.foreground = QColor("#F9FAFB");
        t.foregroundMuted = QColor("#9CA3AF");

        // Таблица
        t.tableBackground = QColor("#1F2937");
        t.tableHeader = QColor("#374151");
        t.tableHeaderText = QColor("#E5E7EB");
        t.tableRowAlt = QColor("#283548");
        t.tableBorder = QColor("#4B5563");
        t.tableGridline = QColor("#374151");  // Более темные линии для тёмной темы
        t. tableSelection = QColor("#1E3A5F");

        // Кнопки
        t. buttonPrimary = QColor("#60A5FA");
        t.buttonPrimaryHover = QColor("#93C5FD");
        t.buttonPrimaryText = QColor("#1F2937");
        t.buttonSecondary = QColor("#374151");
        t.buttonSecondaryHover = QColor("#4B5563");
        t.buttonSecondaryText = QColor("#F9FAFB");
        t.buttonDanger = QColor("#7F1D1D");
        t.buttonDangerHover = QColor("#991B1B");

        // Акценты для наград
        t. awardsMax = QColor("#34D399");
        t.awardsMin = QColor("#FCD34D");
        t.awardsZero = QColor("#6B7280");

        // Статусы
        t.success = QColor("#065F46");
        t.warning = QColor("#92400E");
        t.error = QColor("#991B1B");

        // Границы
        t.border = QColor("#4B5563");
        t.shadow = QColor(0, 0, 0, 50);

        return t;
    }
};

#endif // THEMES_H