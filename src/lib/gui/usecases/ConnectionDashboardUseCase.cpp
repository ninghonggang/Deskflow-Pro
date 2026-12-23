/*
 * Deskflow-Pro
 */

#include "usecases/ConnectionDashboardUseCase.h"

#include <QLabel>
#include <QObject>
#include <QStyle>

namespace deskflow::gui::usecases {

using deskflow::core::ConnectionState;

namespace {

QString primaryLinkLabel(const ConnectionDashboardViewModel &model)
{
  switch (model.state) {
  case ConnectionState::Connected:
    if (model.connectedPeerCount > 0) {
      return QObject::tr("入站已连接 %n 台", "", model.connectedPeerCount);
    }
    return QObject::tr("入站已连接");
  case ConnectionState::Connecting:
    return QObject::tr("入站连接中…");
  case ConnectionState::Listening:
    if (model.connectedPeerCount > 0) {
      return QObject::tr("入站已连接 %n 台", "", model.connectedPeerCount);
    }
    return QObject::tr("入站监听中");
  case ConnectionState::Disconnected:
  default:
    return model.coreRunning ? QObject::tr("入站未就绪") : QObject::tr("Core 未运行");
  }
}

QString outboundLinkLabel(const ConnectionDashboardViewModel &model)
{
  if (!model.meshOutboundRunning) {
    return QObject::tr("出站未启动");
  }
  if (model.meshOutboundConnected) {
    return QObject::tr("出站已连接");
  }
  return QObject::tr("出站连接中…");
}

} // namespace

QString ConnectionDashboardUseCase::symmetricSummaryLine(const ConnectionDashboardViewModel &model)
{
  if (!model.symmetricMesh) {
    return {};
  }
  return primaryLinkLabel(model) + QObject::tr(" · ") + outboundLinkLabel(model);
}

void ConnectionDashboardUseCase::apply(QLabel *badge, const ConnectionDashboardViewModel &model)
{
  if (!badge) {
    return;
  }

  QString text;
  const char *stateProp = "idle";

  if (model.symmetricMesh) {
    text = symmetricSummaryLine(model);
    const bool primaryOk = model.state == ConnectionState::Connected ||
                           (model.state == ConnectionState::Listening && model.connectedPeerCount > 0);
    const bool outboundOk = model.meshOutboundConnected;
    const bool outboundPending = model.meshOutboundRunning && !model.meshOutboundConnected;
    if (!model.coreRunning) {
      stateProp = "idle";
    } else if (primaryOk && outboundOk) {
      stateProp = "";
    } else if (primaryOk || outboundOk || outboundPending || model.state == ConnectionState::Connecting) {
      stateProp = "warn";
    } else {
      stateProp = "warn";
    }
    if (model.tlsEnabled && model.state == ConnectionState::Connected && model.meshOutboundConnected) {
      text += QObject::tr(" · TLS");
    }
  } else {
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
  }

  badge->setProperty("state", QString::fromUtf8(stateProp));
  badge->style()->unpolish(badge);
  badge->style()->polish(badge);
  badge->setText(text);
}

} // namespace deskflow::gui::usecases