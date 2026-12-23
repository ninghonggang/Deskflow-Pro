/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2025 - 2026 Chris Rizzitello <sithlord48@gmail.com>
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "LogWidget.h"

#include <gui/Logger.h>
#include <gui/StyleUtils.h>
#include "common/Settings.h"

#include <QPlainTextEdit>
#include <QScrollBar>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>

namespace {

int clampLogMaxLines(int requested)
{
  return qBound(200, requested, 5000);
}

} // namespace

LogWidget::LogWidget(QWidget *parent) : QWidget{parent}, m_textLog{new QPlainTextEdit(this)}
{
  m_textLog->setReadOnly(true);
  applyMaxBlockCount();
  m_textLog->setLineWrapMode(QPlainTextEdit::WidgetWidth);
  m_textLog->setFont(fixedFont());

  m_flushTimer = new QTimer(this);
  m_flushTimer->setSingleShot(true);
  m_flushTimer->setInterval(80);
  connect(m_flushTimer, &QTimer::timeout, this, &LogWidget::flushPendingLines);

  auto layout = new QVBoxLayout;
  layout->setContentsMargins(0, 0, 0, 0);
  layout->addWidget(m_textLog);

  setLayout(layout);

  connect(deskflow::gui::Logger::instance(), &deskflow::gui::Logger::newLine, this, &LogWidget::appendLine);
}

void LogWidget::applyMaxBlockCount()
{
  const int maxLines = clampLogMaxLines(Settings::value(Settings::Gui::LogMaxLines).toInt());
  m_textLog->setMaximumBlockCount(maxLines);
}

void LogWidget::appendLine(const QString &msg)
{
  m_pendingLines.append(msg);
  if (m_pendingLines.size() > 400) {
    // Drop bulk of a flood so the GUI thread cannot stall on a single flush.
    m_pendingLines = m_pendingLines.mid(m_pendingLines.size() - 200);
  }
  if (!m_flushTimer->isActive()) {
    m_flushTimer->start();
  }
}

void LogWidget::flushPendingLines()
{
  if (m_pendingLines.isEmpty()) {
    return;
  }

  applyMaxBlockCount();

  const bool stickToEnd =
      m_textLog->verticalScrollBar()->value() >= m_textLog->verticalScrollBar()->maximum() - 4;

  m_textLog->setUpdatesEnabled(false);
  m_textLog->appendPlainText(m_pendingLines.join(QLatin1Char('\n')));
  m_pendingLines.clear();
  m_textLog->setUpdatesEnabled(true);

  if (stickToEnd) {
    m_textLog->verticalScrollBar()->setValue(m_textLog->verticalScrollBar()->maximum());
  }
}

void LogWidget::findNext(const QString &text)
{
  flushPendingLines();
  if (text.isEmpty())
    return;

  if (!m_textLog->find(text)) {
    m_textLog->moveCursor(QTextCursor::Start);
    m_textLog->find(text);
  }
}

void LogWidget::findPrevious(const QString &text)
{
  flushPendingLines();
  if (text.isEmpty())
    return;

  if (!m_textLog->find(text, QTextDocument::FindBackward)) {
    m_textLog->moveCursor(QTextCursor::End);
    m_textLog->find(text, QTextDocument::FindBackward);
  }
}