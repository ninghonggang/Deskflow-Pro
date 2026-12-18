/*
 * Deskflow-Pro — main window connection/topology presentation (no core logic)
 */

#pragma once

#include <QList>
#include <QString>
#include <QStringList>

class QLabel;
class QVBoxLayout;
class QWidget;

namespace deskflow::gui::usecases {

struct ProPeerRow
{
  QString screenName;
  QString detailLine;
};

class ProConnectionPanelUseCase
{
public:
  static void applyTitleMeta(QLabel *label, const QString &screenName, const QString &ipSummary);
  static void applyHeaderMeta(QLabel *label, bool groupConnected, bool tlsEnabled,
                              const QString &activeScreenName = QString());
  static void applyDiscoveryLine(QLabel *label, const QString &lastPeerHost, bool discoveryActive, bool meshEnabled,
                                 bool meshLinked);
  static void rebuildTopology(QWidget *host, const QString &localScreenName, const QStringList &configuredPeers);
  static void rebuildPeerList(QVBoxLayout *layout, const QList<ProPeerRow> &peers);
};

} // namespace deskflow::gui::usecases