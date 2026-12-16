#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformOrigin.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleTransformData final : public RefCounted<StyleTransformData>
  {
  public:
    css::computed::Transform Transform;
    uint8 TransformBox : EnumBitWidth<css::computed::TransformBox>;
    css::computed::TransformOrigin Origin;

    KRYS_NODISCARD static Ref<StyleTransformData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleTransformData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleTransformData &) const noexcept;

  private:
    StyleTransformData() noexcept;

    StyleTransformData(const StyleTransformData &other) noexcept;
  };
}
