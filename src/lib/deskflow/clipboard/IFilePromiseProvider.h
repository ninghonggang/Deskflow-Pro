/*
 * Deskflow-Pro — async lazy file clipboard pull port (Phase 1.1)
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 *
 * Must not block the caller (especially OS paste/tap/render hooks).
 * Completion runs on the deskflow event thread unless a platform adapter
 * documents a narrower contract.
 */

#pragma once

#include <functional>
#include <string>
#include <vector>

namespace deskflow::clipboard {

class IFilePromiseProvider
{
public:
  using FetchDone = std::function<void(bool ok, std::vector<std::string> paths)>;

  virtual ~IFilePromiseProvider() = default;

  //! Request staged file paths for \p itemIndex (-1 = all items flattened).
  virtual void fetchAsync(int itemIndex, FetchDone done) = 0;
};

} // namespace deskflow::clipboard