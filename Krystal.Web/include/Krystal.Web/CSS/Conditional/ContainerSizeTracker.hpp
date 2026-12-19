#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Element;
  class RenderView;
}

namespace krys::web::css
{
  /// @brief The sizes size container queries were last evaluated against, so a layout that changes one
  /// restyles the container's contents.
  /// @see https://drafts.csswg.org/css-conditional-5/#container-queries
  class ContainerSizeTracker
  {
    KRYS_NON_COPY_MOVABLE(ContainerSizeTracker);

  private:
    /// @brief Each container's size, by address; the weak pointer tells a destroyed container from a new one
    /// at the same address.
    HashMap<const Element *, Pair<WeakPtr<const Element>, LayoutSize>> _sizes;

  public:
    ContainerSizeTracker() noexcept;

    ~ContainerSizeTracker() noexcept;

    /// @brief Invalidates the containers in @p renderView whose queried size changed since the last call,
    /// and notes them in @p invalidated; one already in it isn't invalidated again, so an unstable layout
    /// can't loop.
    /// @return Whether any was invalidated.
    bool InvalidateResizedContainers(const RenderView &renderView,
                                     HashSet<const Element *> &invalidated) noexcept;
  };
}
