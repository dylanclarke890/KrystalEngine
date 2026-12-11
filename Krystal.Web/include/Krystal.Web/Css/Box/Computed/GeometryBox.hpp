#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief A box a shape, clip path or motion path is drawn against; `BoxMissing` when none was given.
  // https://drafts.csswg.org/css-box-4/#typedef-geometry-box
  enum class GeometryBox : uint8
  {
    BoxMissing,
    MarginBox,
    BorderBox,
    PaddingBox,
    ContentBox,
    FillBox,
    StrokeBox,
    ViewBox,
  };

  consteval auto EnumKeywords(GeometryBox) noexcept
  {
    return KeywordTable<GeometryBox>({
      {GeometryBox::MarginBox, ValueId::MarginBox},
      {GeometryBox::BorderBox, ValueId::BorderBox},
      {GeometryBox::PaddingBox, ValueId::PaddingBox},
      {GeometryBox::ContentBox, ValueId::ContentBox},
      {GeometryBox::FillBox, ValueId::FillBox},
      {GeometryBox::StrokeBox, ValueId::StrokeBox},
      {GeometryBox::ViewBox, ValueId::ViewBox},
    });
  }

  /// @brief The box @p transformBox names.
  KRYS_NODISCARD GeometryBox ToGeometryBox(TransformBox transformBox) noexcept;
}
