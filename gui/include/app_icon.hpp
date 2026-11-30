#ifndef MK_GUI_APP_ICON_HPP
#define MK_GUI_APP_ICON_HPP

#include <QIcon>

namespace mk::gui {

/*
 * Иконка приложения, нарисованная в коде. Не требует внешних файлов
 * и плагинов: без неё Qt показывает стандартную системную иконку.
 */
QIcon make_app_icon();

}

#endif
