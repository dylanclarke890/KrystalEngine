#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderRadius.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderSide.hpp"
#include "Krystal.Web/CSS/Borders/Computed/CornerShapeValue.hpp"
#include "Krystal.Web/CSS/Box/Computed/Margin.hpp"
#include "Krystal.Web/CSS/Box/Computed/Padding.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleBorderImageData.hpp"
#include "Krystal.Web/CSS/Position/Computed/Inset.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleSurroundData final : public RefCounted<StyleSurroundData>
  {
  public:
    // Whether these properties were set explicitly, here to pack against the reference count.
    bool HasExplicitlySetBorderBottomLeftRadius : 1;
    bool HasExplicitlySetBorderBottomRightRadius : 1;
    bool HasExplicitlySetBorderTopLeftRadius : 1;
    bool HasExplicitlySetBorderTopRightRadius : 1;

    DataRef<StyleBorderImageData> BorderImage;
    css::computed::BorderSide BorderBottom;
    css::computed::BorderRadius BorderRadii;
    css::computed::BorderSide BorderLeft;
    css::computed::BorderSide BorderRight;
    css::computed::BorderSide BorderTop;
    css::computed::InsetBox Inset;
    RectCorners<css::computed::CornerShapeValue> CornerShapes;
    css::computed::MarginBox Margin;
    css::computed::PaddingBox Padding;

    KRYS_NODISCARD static Ref<StyleSurroundData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleSurroundData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleSurroundData &) const noexcept;

  private:
    StyleSurroundData() noexcept;

    StyleSurroundData(const StyleSurroundData &other) noexcept;
  };
}
