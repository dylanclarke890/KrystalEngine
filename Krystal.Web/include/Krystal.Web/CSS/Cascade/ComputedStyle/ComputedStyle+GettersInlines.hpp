#pragma once

#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"

#define KRYS_COMPUTED_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP 1
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleProperties+GettersInlines.hpp"
#undef KRYS_COMPUTED_STYLE_PROPERTIES_GETTERS_INLINES_INCLUDE_TRAP

namespace krys::web::css
{
  // Each comparison is true without reading the values when the styles share the group they're in.

  inline bool ComputedStyle::ColumnSpanEqual(const ComputedStyle &other) const noexcept
  {
    const auto &rareData = _nonInheritedData->RareData;
    const auto &otherRareData = other._nonInheritedData->RareData;
    return rareData.get() == otherRareData.get()
           || rareData->Multicol.ColumnSpan == otherRareData->Multicol.ColumnSpan;
  }

  inline bool ComputedStyle::ContainerTypeAndNamesEqual(const ComputedStyle &other) const noexcept
  {
    return _nonInheritedData->RareData.get() == other._nonInheritedData->RareData.get()
           || (ContainerType() == other.ContainerType() && ContainerNames() == other.ContainerNames());
  }

  inline bool ComputedStyle::ScrollPaddingEqual(const ComputedStyle &other) const noexcept
  {
    const auto &rareData = _nonInheritedData->RareData;
    const auto &otherRareData = other._nonInheritedData->RareData;
    return rareData.get() == otherRareData.get()
           || rareData->ScrollSnap.ScrollPadding == otherRareData->ScrollSnap.ScrollPadding;
  }

  inline bool ComputedStyle::FontCascadeEqual(const ComputedStyle &other) const noexcept
  {
    const auto &fontData = _rareInheritedData->Fonts.FontData;
    const auto &otherFontData = other._rareInheritedData->Fonts.FontData;
    return fontData.get() == otherFontData.get() || fontData->FontCascade == otherFontData->FontCascade;
  }

  inline const computed::BorderSide &ComputedStyle::BorderBefore() const noexcept
  {
    return BorderBefore(GetWritingMode());
  }

  inline const computed::BorderSide &ComputedStyle::BorderAfter() const noexcept
  {
    return BorderAfter(GetWritingMode());
  }

  inline const computed::BorderSide &ComputedStyle::BorderStart() const noexcept
  {
    return BorderStart(GetWritingMode());
  }

  inline const computed::BorderSide &ComputedStyle::BorderEnd() const noexcept
  {
    return BorderEnd(GetWritingMode());
  }

  inline computed::Number<NonNegative> ComputedStyle::AspectRatioLogicalWidth() const noexcept
  {
    const auto &ratio = AspectRatio();
    return GetWritingMode().IsHorizontal() ? ratio.Width() : ratio.Height();
  }

  inline computed::Number<NonNegative> ComputedStyle::AspectRatioLogicalHeight() const noexcept
  {
    const auto &ratio = AspectRatio();
    return GetWritingMode().IsHorizontal() ? ratio.Height() : ratio.Width();
  }

  inline double ComputedStyle::LogicalAspectRatio() const noexcept
  {
    auto ratio = AspectRatio().TryRatio();
    krys_debug_assert(ratio);
    auto widthOverHeight = ratio->Numerator.Value / ratio->Denominator.Value;
    return GetWritingMode().IsHorizontal() ? widthOverHeight : 1 / widthOverHeight;
  }

  inline computed::BoxSizing ComputedStyle::BoxSizingForAspectRatio() const noexcept
  {
    return AspectRatio().IsAutoAndRatio() ? computed::BoxSizing::ContentBox : BoxSizing();
  }

  inline const computed::GapGutter &ComputedStyle::Gap(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? ColumnGap() : RowGap();
  }

  inline const computed::GridTrackSizes &
    ComputedStyle::GridAutoList(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridAutoColumns() : GridAutoRows();
  }

  inline const computed::GridTemplateList &
    ComputedStyle::GridTemplateList(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridTemplateColumns() : GridTemplateRows();
  }

  inline const computed::GridPosition &
    ComputedStyle::GridItemStart(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridItemColumnStart() : GridItemRowStart();
  }

  inline const computed::GridPosition &
    ComputedStyle::GridItemEnd(GridTrackSizingDirection direction) const noexcept
  {
    return direction == GridTrackSizingDirection::Columns ? GridItemColumnEnd() : GridItemRowEnd();
  }
}
