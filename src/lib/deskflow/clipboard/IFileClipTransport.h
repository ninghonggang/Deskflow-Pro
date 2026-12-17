/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

namespace deskflow::clipboard {

//! Strategy interface for wire-level file clipboard transport (1.9 lazy vs 1.8 eager).
class IFileClipTransport
{
public:
  virtual ~IFileClipTransport() = default;

  virtual bool isLazy() const = 0;
};

class LazyFileClipTransport final : public IFileClipTransport
{
public:
  bool isLazy() const override
  {
    return true;
  }
};

class EagerFileClipTransport final : public IFileClipTransport
{
public:
  bool isLazy() const override
  {
    return false;
  }
};

} // namespace deskflow::clipboard