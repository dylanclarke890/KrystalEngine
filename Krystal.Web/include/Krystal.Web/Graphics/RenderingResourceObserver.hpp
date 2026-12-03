#pragma once

#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/Graphics/RenderingResourceIdentifier.hpp"

namespace krys::web
{
  /// @brief Keeps something a renderer made for a rendering resource, such as an image's texture, and lets it
  /// go when the resource is destroyed.
  class RenderingResourceObserver : public AbstractRefCountedAndCanMakeWeakPtr<RenderingResourceObserver>
  {
  public:
    /// @brief The resource @p identifier identifies is being destroyed.
    virtual void ReleaseRenderingResource(RenderingResourceIdentifier identifier) noexcept = 0;

  protected:
    ~RenderingResourceObserver() noexcept override = default;
  };
}
