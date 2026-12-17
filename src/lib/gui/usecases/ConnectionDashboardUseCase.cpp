/*
 * Deskflow-Pro
 */

#include "usecases/ConnectionDashboardUseCase.h"

#include <QLabel>
#include <QObject>
#include <QStyle>

namespace deskflow::gui::usecases {

using deskflow::core::ConnectionState;

void ConnectionDashboardUseCase::apply(QLabel *badge, const ConnectionDashboardViewModel &model)
{
  if (!badge) {
    return;
  }

  QString text;
  const char *stateProp = "idle";
  switch (model.state) {
  case ConnectionState::Connected:
    if (model.connectedPeerCount > 0) {
      text = QObject::tr("已连接 %n 台", "", model.connectedPeerCount);
    } else {
      text = QObject::tr("已连接");
    }
    stateProp = "";
    break;
  case ConnectionState::Connecting:
    text = QObject::tr("连接中…");
    stateProp = "warn";
    break;
  case ConnectionState::Listening:
    text = QObject::tr("监听中");
    stateProp = "";
    break;
  case ConnectionState::Disconnected:
  default:
    text = model.coreRunning ? QObject::tr("未连接") : QObject::tr("Core 未运行");
    stateProp = model.coreRunning ? "warn" : "idle";
    break;
  }

  if (model.tlsEnabled && model.state == ConnectionState::Connected) {
    text += QObject::tr(" · TLS");
  }

  badge->setProperty("state", QString::fromUtf8(stateProp));
  badge->style()->unpolish(badge);
  badge->style()->polish(badge);
  badge->setText(text);
}

} // namespace deskflow::gui::usecases