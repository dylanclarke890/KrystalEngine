#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/FontData.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/CSS/Tables/Computed/BorderSpacing.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class InheritedData final : public RefCounted<InheritedData>
  {
  public:
    css::computed::BorderSpacing BorderSpacing;
    Colour Color;
    css::computed::LineHeight LineHeight;
    DataRef<computed::FontData> FontData;

    KRYS_NODISCARD static Ref<InheritedData> Create() noexcept;

    KRYS_NODISCARD Ref<InheritedData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const InheritedData &) const noexcept;

    /// @brief Whether the properties inherited through the fast path are the same.
    KRYS_NODISCARD bool InheritedEqualFastPath(const InheritedData &) const noexcept;

    /// @brief Whether the members other than those are the same.
    KRYS_NODISCARD bool InheritedEqual(const InheritedData &) const noexcept;

    /// @brief Copies the properties inherited through the fast path from @p other.
    void InheritFromFastPath(const InheritedData &other) noexcept;

  private:
    InheritedData() noexcept;

    InheritedData(const InheritedData &other) noexcept;
  };
}
