/*
 * Deskflow-Pro
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "ScreenIdentityFactory.h"

#if defined(WIN32)
#include "MSScreenIdentity.h"
#elif defined(__APPLE__)
#include "OSXScreenIdentity.h"
#else
#include "deskflow/mesh/IScreenIdentity.h"
#endif

#include <memory>

#if !defined(WIN32) && !defined(__APPLE__)
namespace deskflow::mesh {

class StubScreenIdentity : public IScreenIdentity
{
public:
  [[nodiscard]] QVector<QString> localScreenStableIds() const override
  {
    return {};
  }
  [[nodiscard]] QString screenNameForStableId(const QString &) const override
  {
    return {};
  }
  [[nodiscard]] QRect virtualGeometryForStableId(const QString &) const override
  {
    return {};
  }
  [[nodiscard]] QVector<ScreenCatalogEntry> localScreenCatalog() const override
  {
    return {};
  }
};

} // namespace deskflow::mesh
#endif

std::unique_ptr<deskflow::mesh::IScreenIdentity> createScreenIdentity()
{
#if defined(WIN32)
  return std::make_unique<deskflow::mesh::MSScreenIdentity>();
#elif defined(__APPLE__)
  return std::make_unique<deskflow::mesh::OSXScreenIdentity>();
#else
  return std::make_unique<deskflow::mesh::StubScreenIdentity>();
#endif
}