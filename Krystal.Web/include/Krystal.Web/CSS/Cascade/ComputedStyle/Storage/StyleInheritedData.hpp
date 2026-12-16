#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleFontData.hpp"
#include "Krystal.Web/CSS/Inline/Computed/LineHeight.hpp"
#include "Krystal.Web/CSS/Tables/Computed/BorderSpacing.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleInheritedData final : public RefCounted<StyleInheritedData>
  {
  public:
    css::computed::BorderSpacing BorderSpacing;
    Colour Color;
    css::computed::LineHeight LineHeight;
    DataRef<StyleFontData> FontData;

    KRYS_NODISCARD static Ref<StyleInheritedData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleInheritedData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleInheritedData &) const noexcept;

    /// @brief Whether the properties inherited through the fast path are the same.
    KRYS_NODISCARD bool InheritedEqualFastPath(const StyleInheritedData &) const noexcept;

    /// @brief Whether the members other than those are the same.
    KRYS_NODISCARD bool InheritedEqual(const StyleInheritedData &) const noexcept;

    /// @brief Copies the properties inherited through the fast path from @p other.
    void InheritFromFastPath(const StyleInheritedData &other) noexcept;

  private:
    StyleInheritedData() noexcept;

    StyleInheritedData(const StyleInheritedData &other) noexcept;
  };
}
