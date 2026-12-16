#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Transform.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformOrigin.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class TransformData final : public RefCounted<TransformData>
  {
  public:
    css::computed::Transform Transform;
    uint8 TransformBox : EnumBitWidth<css::computed::TransformBox>;
    css::computed::TransformOrigin Origin;

    KRYS_NODISCARD static Ref<TransformData> Create() noexcept;

    KRYS_NODISCARD Ref<TransformData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const TransformData &) const noexcept;

  private:
    TransformData() noexcept;

    TransformData(const TransformData &other) noexcept;
  };
}
