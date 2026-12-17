/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "deskflow/clipboard/IClipboardFilePort.h"
#include "deskflow/clipboard/PlatformClipboardModuleRegistry.h"
#include "deskflow/clipboard/SafeClipboardFilePort.h"

#include <QtTest>

namespace deskflow::clipboard {

class ThrowingFilePort final : public IClipboardFilePort
{
public:
  CapabilitySet capabilities() const override
  {
    return kPlatformFileRead | kPlatformFilePromise;
  }

  bool getFilePaths(ClipboardID, std::vector<std::string> &) const override
  {
    return false;
  }

  bool setFilePromise(const std::vector<std::string> &, FilePromiseFetch) override
  {
    return false;
  }

  void clearFilePromise() override
  {
  }
};

} // namespace deskflow::clipboard

class ClipboardModuleRegistryTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void builtinModulesRegisterAndSelect()
  {
    deskflow::clipboard::registerBuiltinClipboardModules();
    const auto &registry = deskflow::clipboard::PlatformClipboardModuleRegistry::instance();
    QVERIFY(registry.activeModule() != nullptr);
    const auto port = registry.createSafeFilePort(nullptr);
    QVERIFY(port != nullptr);
  }

  void safePortSurvivesFailingInner()
  {
    auto inner = std::make_unique<deskflow::clipboard::ThrowingFilePort>();
    auto safe = std::make_unique<deskflow::clipboard::SafeClipboardFilePort>(std::move(inner));
    QVERIFY(safe != nullptr);
    QVERIFY(!safe->setFilePromise({"x"}, [](int) { return std::vector<std::string>{}; }));
    safe->clearFilePromise();
  }
};

QTEST_MAIN(ClipboardModuleRegistryTests)
#include "ClipboardModuleRegistryTests.moc"