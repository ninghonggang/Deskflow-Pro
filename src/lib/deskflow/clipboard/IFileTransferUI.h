/*
 * Deskflow-Pro — MB-CL7 file transfer progress/failure surface (core → GUI)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>
#include <QtGlobal>

namespace deskflow::clipboard {

class IFileTransferUI
{
public:
  virtual ~IFileTransferUI() = default;

  virtual void reportProgress(const QString &phase, qint64 done, qint64 total, const QString &peer) = 0;
  virtual void reportFailed(const QString &peer, const QString &direction, const QString &reason) = 0;
};

class IpcFileTransferUI final : public IFileTransferUI
{
public:
  void reportProgress(const QString &phase, qint64 done, qint64 total, const QString &peer) override;
  void reportFailed(const QString &peer, const QString &direction, const QString &reason) override;
};

[[nodiscard]] IFileTransferUI &fileTransferUI();

} // namespace deskflow::clipboard