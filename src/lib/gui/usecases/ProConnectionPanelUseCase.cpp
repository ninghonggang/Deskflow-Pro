/*
 * Deskflow-Pro
 */

#include "usecases/ProConnectionPanelUseCase.h"

#include "common/PlatformInfo.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QObject>
#include <QPushButton>
#include <QVBoxLayout>

namespace deskflow::gui::usecases {

namespace {
QLabel *makeSectionTitle(QWidget *parent, const QString &text)
{
  auto *label = new QLabel(text, parent);
  label->setObjectName(QStringLiteral("lblProPanelTitle"));
  return label;
}

QLabel *makeTopologyNode(QWidget *parent, const QString &title, const QString &subtitle)
{
  auto *node = new QLabel(parent);
  node->setObjectName(QStringLiteral("lblProTopologyNode"));
  node->setAlignment(Qt::AlignCenter);
  node->setText(QStringLiteral("<b>%1</b><br><span style='color:#64748B;font-weight:400;font-size:12px'>%2</span>")
                    .arg(title.toHtmlEscaped(), subtitle.toHtmlEscaped()));
  node->setTextFormat(Qt::RichText);
  return node;
}

QFrame *makePeerCard(QWidget *parent, const ProPeerRow &row)
{
  auto *card = new QFrame(parent);
  card->setObjectName(QStringLiteral("frameProPeerCard"));
  auto *lay = new QVBoxLayout(card);
  lay->setContentsMargins(12, 10, 12, 10);
  lay->setSpacing(4);
  auto *name = new QLabel(row.screenName, card);
  name->setObjectName(QStringLiteral("lblProPeerName"));
  auto *detail = new QLabel(row.detailLine, card);
  detail->setObjectName(QStringLiteral("lblProPeerDetail"));
  detail->setWordWrap(true);
  lay->addWidget(name);
  lay->addWidget(detail);
  return card;
}
} // namespace

void ProConnectionPanelUseCase::applyTitleMeta(QLabel *label, const QString &screenName, const QString &ipSummary)
{
  if (!label) {
    return;
  }
  label->setText(QObject::tr("本机 %1 · %2").arg(screenName, ipSummary));
}

void ProConnectionPanelUseCase::applyHeaderMeta(QLabel *label, bool groupConnected, bool tlsEnabled,
                                               const QString &activeScreenName)
{
  if (!label) {
    return;
  }
  QString line =
      groupConnected ? QObject::tr("组内对等 · 已连接") : QObject::tr("组内对等 · 配对后越过屏幕边缘即可切换操作设备");
  if (!activeScreenName.trimmed().isEmpty()) {
    line += QObject::tr(" · 当前操作 %1").arg(activeScreenName.trimmed());
  }
  if (tlsEnabled) {
    line += QStringLiteral(" · TLS");
  }
  label->setText(line);
}

void ProConnectionPanelUseCase::applyDiscoveryLine(QLabel *label, const QString &lastPeerHost, bool discoveryActive,
                                                 bool meshEnabled, bool meshLinked)
{
  if (!label) {
    return;
  }
  if (meshEnabled) {
    if (meshLinked) {
      label->setText(QObject::tr("发现：组内已联通（TCP 24800 · 出站 UDP 24801 寻址）"));
      return;
    }
    if (discoveryActive) {
      label->setText(
          QObject::tr("发现：正在 UDP 24801 广播寻址（对端需在 server 网格登记本机屏名，且 TLS+指纹验证已开）"));
      return;
    }
    if (!lastPeerHost.isEmpty()) {
      label->setText(
          QObject::tr("发现：UDP 24801 + 备用地址 %1（ShareMouse 式同网发现，非组密钥广播；密钥用于配对入组）")
              .arg(lastPeerHost));
    } else {
      label->setText(QObject::tr(
          "发现：对称 mesh 出站会 UDP 24801 广播；请同 Wi‑Fi/网段、放行 24800/24801，并在两台 screen 布局中互相有对方屏名"));
    }
    return;
  }
  if (discoveryActive) {
    label->setText(QObject::tr("发现：正在搜索组内设备（UDP 24801）"));
    return;
  }
  if (!lastPeerHost.isEmpty()) {
    label->setText(QObject::tr("发现：UDP 24801 · 上次成功 %1").arg(lastPeerHost));
  } else {
    label->setText(QObject::tr("发现：UDP 24801"));
  }
}

void ProConnectionPanelUseCase::rebuildTopology(QWidget *host, const QString &localScreenName,
                                                const QStringList &configuredPeers)
{
  if (!host) {
    return;
  }
  if (QLayout *oldLayout = host->layout()) {
    while (oldLayout->count() > 0) {
      QLayoutItem *item = oldLayout->takeAt(0);
      if (QWidget *widget = item->widget()) {
        delete widget;
      }
      delete item;
    }
    delete oldLayout;
  }

  auto *layout = new QHBoxLayout(host);
  layout->setContentsMargins(8, 16, 8, 16);
  layout->setSpacing(12);
  layout->addStretch();

  const auto platformLabel = deskflow::platform::isMac() ? QObject::tr("Mac") : QObject::tr("本机");
  layout->addWidget(makeTopologyNode(host, platformLabel, localScreenName));

  int shown = 0;
  constexpr int kMaxPeerNodes = 4;
  for (const auto &peer : configuredPeers) {
    if (peer.trimmed().isEmpty()) {
      continue;
    }
    if (peer.compare(localScreenName, Qt::CaseInsensitive) == 0) {
      continue;
    }
    if (shown >= kMaxPeerNodes) {
      break;
    }
    ++shown;
    auto *link = new QFrame(host);
    link->setObjectName(QStringLiteral("frameProTopologyLink"));
    link->setFixedSize(40, 2);
    layout->addWidget(link, 0, Qt::AlignVCenter);
    const auto nodeTitle =
        peer.startsWith(QStringLiteral("DESKTOP"), Qt::CaseInsensitive) ? QObject::tr("Windows") : QObject::tr("组内对端");
    auto *node = makeTopologyNode(host, nodeTitle, peer);
    node->setMinimumWidth(120);
    layout->addWidget(node);
  }

  layout->addStretch();
}

void ProConnectionPanelUseCase::rebuildPeerList(QVBoxLayout *layout, const QList<ProPeerRow> &peers)
{
  if (!layout) {
    return;
  }
  while (layout->count() > 0) {
    auto *item = layout->takeAt(0);
    if (item->widget()) {
      item->widget()->deleteLater();
    }
    delete item;
  }

  QWidget *parent = nullptr;
  if (layout->parent() && layout->parent()->isWidgetType()) {
    parent = static_cast<QWidget *>(layout->parent());
  }

  for (const auto &row : peers) {
    layout->addWidget(makePeerCard(parent, row));
  }
}

} // namespace deskflow::gui::usecases