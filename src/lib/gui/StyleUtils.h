/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2024 Synergy App Ltd
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QDir>
#include <QFileInfoList>
#include <QFontDatabase>
#include <QIcon>
#include <QPalette>
#include <QStyleHints>

#include "common/Constants.h"

namespace deskflow::gui {

/**
 * @brief Detects dark mode in a universal manner (all Qt versions).
 * Until better platform support is added, it's more reliable to use the old way (compare text and window lightness),
 * because the newer versions in Qt 6.5+ are not always correct and some return `UnknownScheme`.
 * https://www.qt.io/blog/dark-mode-on-windows-11-with-qt-6.5
 */
inline bool isDarkMode()
{
  const QPalette defaultPalette;
  const auto text = defaultPalette.color(QPalette::WindowText);
  const auto window = defaultPalette.color(QPalette::Window);
  return text.lightness() > window.lightness();
}
/**
 * @brief get a string for the iconMode
 * @returns "dark" or "light"
 */
inline QString iconMode()
{
  return isDarkMode() ? QStringLiteral("dark") : QStringLiteral("light");
}

inline QString iconPackThemeName()
{
  // Bundled QRC icons live under deskflow-light / deskflow-dark (not kAppId).
  return QStringLiteral("deskflow-%1").arg(iconMode());
}

inline QIcon iconFromTheme(const QString &name)
{
  QIcon icon = QIcon::fromTheme(name);
  if (!icon.isNull()) {
    return icon;
  }
  const QString mode = iconMode();
  const auto themed = [&](const QString &subdir) {
    return QIcon(QStringLiteral(":/icons/deskflow-%1/%2/64/%3.svg").arg(mode, subdir, name));
  };
  icon = themed(QStringLiteral("devices"));
  if (icon.isNull()) {
    icon = themed(QStringLiteral("places"));
  }
  if (icon.isNull()) {
    icon = themed(QStringLiteral("actions"));
  }
  return icon;
}

inline QPixmap iconPixmapFromTheme(const QString &name, const QSize &size)
{
  return iconFromTheme(name).pixmap(size);
}

inline void updateIconTheme()
{
  const auto themeName = iconPackThemeName();
  if (QIcon::themeName().isEmpty() || QIcon::themeName().startsWith(QStringLiteral("deskflow"))) {
    QIcon::setThemeName(themeName);
  } else {
    QIcon::setFallbackThemeName(themeName);
  }
  QIcon::setFallbackSearchPaths({QStringLiteral(":/icons/%1").arg(themeName)});
}
} // namespace deskflow::gui

inline QFont fixedFont()
{
#if defined(Q_OS_WIN)
  QFont f({"Hack", "Liberation Mono", "Monospace", "Andale Mono"});
  f.setStyleHint(QFont::Monospace);
#else
  QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
#endif

#if defined(Q_OS_MACOS)
  f.setPointSize(12);
#endif
  return f;
}
