/*
 * Deskflow-Pro — MB-L1 layout compiler tests
 */

#include "gui/config/ServerConfig.h"
#include "gui/layout/ServerConfigLayoutCompiler.h"
#include "deskflow/mesh/ScreenLayout.h"

#include <QtTest/QtTest>

class ServerConfigLayoutCompilerTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void rejectsEmptyLayout();
  void rejectsSingleScreenRow();
};

void ServerConfigLayoutCompilerTests::rejectsEmptyLayout()
{
  deskflow::mesh::ScreenLayout layout;
  ServerConfig config;
  deskflow::layout::LayoutCompileParams params;
  params.localComputerName = QStringLiteral("MacA");
  params.gridHeight = 2;
  QVERIFY(!deskflow::layout::defaultLayoutCompiler().compile(layout, config, params));
}

void ServerConfigLayoutCompilerTests::rejectsSingleScreenRow()
{
  deskflow::mesh::ScreenLayout layout;
  deskflow::mesh::ScreenPlacement a;
  a.screenName = QStringLiteral("MacA");
  a.hostComputerName = QStringLiteral("MacA");
  a.virtualRect = QRect(0, 0, 1920, 1080);
  layout.placements = {a};

  ServerConfig config;
  deskflow::layout::LayoutCompileParams params;
  params.localComputerName = QStringLiteral("MacA");
  params.gridHeight = 2;
  QVERIFY(!deskflow::layout::defaultLayoutCompiler().compile(layout, config, params));
}

QTEST_MAIN(ServerConfigLayoutCompilerTests)
#include "ServerConfigLayoutCompilerTests.moc"