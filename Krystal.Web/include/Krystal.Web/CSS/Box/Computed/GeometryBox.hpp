#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformBox.hpp"
#include "Krystal.Web/CSS/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css::computed
{
  /// @brief A box a shape, clip path or motion path is drawn against; `BoxMissing` when none was given.
  /// @see https://drafts.csswg.org/css-box-4/#typedef-geometry-box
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
      {GeometryBox::MarginBox, KeywordId::MarginBox},
      {GeometryBox::BorderBox, KeywordId::BorderBox},
      {GeometryBox::PaddingBox, KeywordId::PaddingBox},
      {GeometryBox::ContentBox, KeywordId::ContentBox},
      {GeometryBox::FillBox, KeywordId::FillBox},
      {GeometryBox::StrokeBox, KeywordId::StrokeBox},
      {GeometryBox::ViewBox, KeywordId::ViewBox},
    });
  }

  /// @brief The box @p transformBox names.
  KRYS_NODISCARD GeometryBox ToGeometryBox(TransformBox transformBox) noexcept;
}
