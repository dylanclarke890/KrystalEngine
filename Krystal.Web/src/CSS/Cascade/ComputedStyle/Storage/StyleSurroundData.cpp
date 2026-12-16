#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleSurroundData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleSurroundData::StyleSurroundData() noexcept
      : HasExplicitlySetBorderBottomLeftRadius(false), HasExplicitlySetBorderBottomRightRadius(false),
        HasExplicitlySetBorderTopLeftRadius(false), HasExplicitlySetBorderTopRightRadius(false),
        BorderImage(StyleBorderImageData::Create()),
        BorderBottom(
          css::computed::BorderSide {.Color = css::computed::InitialBorderBottomColor(),
                                     .Style = ToUnderlying(css::computed::InitialBorderBottomStyle()),
                                     .Width = css::computed::InitialBorderBottomWidth()}),
        BorderRadii(css::computed::BorderRadius {css::computed::InitialBorderBottomLeftRadius()}),
        BorderLeft(css::computed::BorderSide {.Color = css::computed::InitialBorderLeftColor(),
                                              .Style = ToUnderlying(css::computed::InitialBorderLeftStyle()),
                                              .Width = css::computed::InitialBorderLeftWidth()}),
        BorderRight(
          css::computed::BorderSide {.Color = css::computed::InitialBorderRightColor(),
                                     .Style = ToUnderlying(css::computed::InitialBorderRightStyle()),
                                     .Width = css::computed::InitialBorderRightWidth()}),
        BorderTop(css::computed::BorderSide {.Color = css::computed::InitialBorderTopColor(),
                                             .Style = ToUnderlying(css::computed::InitialBorderTopStyle()),
                                             .Width = css::computed::InitialBorderTopWidth()}),
        Inset(css::computed::InsetBox {css::computed::InitialBottom()}),
        CornerShapes(
          RectCorners<css::computed::CornerShapeValue> {css::computed::InitialCornerBottomLeftShape()}),
        Margin(css::computed::MarginBox {css::computed::InitialMarginBottom()}),
        Padding(css::computed::PaddingBox {css::computed::InitialPaddingBottom()})
  {
  }

  StyleSurroundData::StyleSurroundData(const StyleSurroundData &other) noexcept
      : RefCounted(), HasExplicitlySetBorderBottomLeftRadius(other.HasExplicitlySetBorderBottomLeftRadius),
        HasExplicitlySetBorderBottomRightRadius(other.HasExplicitlySetBorderBottomRightRadius),
        HasExplicitlySetBorderTopLeftRadius(other.HasExplicitlySetBorderTopLeftRadius),
        HasExplicitlySetBorderTopRightRadius(other.HasExplicitlySetBorderTopRightRadius),
        BorderImage(other.BorderImage), BorderBottom(other.BorderBottom), BorderRadii(other.BorderRadii),
        BorderLeft(other.BorderLeft), BorderRight(other.BorderRight), BorderTop(other.BorderTop),
        Inset(other.Inset), CornerShapes(other.CornerShapes), Margin(other.Margin), Padding(other.Padding)
  {
  }

  Ref<StyleSurroundData> StyleSurroundData::Create() noexcept
  {
    return AdoptRef(*new StyleSurroundData);
  }

  Ref<StyleSurroundData> StyleSurroundData::Copy() const noexcept
  {
    return AdoptRef(*new StyleSurroundData(*this));
  }

  bool StyleSurroundData::operator==(const StyleSurroundData &other) const noexcept
  {
    return HasExplicitlySetBorderBottomLeftRadius == other.HasExplicitlySetBorderBottomLeftRadius
           && HasExplicitlySetBorderBottomRightRadius == other.HasExplicitlySetBorderBottomRightRadius
           && HasExplicitlySetBorderTopLeftRadius == other.HasExplicitlySetBorderTopLeftRadius
           && HasExplicitlySetBorderTopRightRadius == other.HasExplicitlySetBorderTopRightRadius
           && BorderImage == other.BorderImage && BorderBottom == other.BorderBottom
           && BorderRadii == other.BorderRadii && BorderLeft == other.BorderLeft
           && BorderRight == other.BorderRight && BorderTop == other.BorderTop && Inset == other.Inset
           && CornerShapes == other.CornerShapes && Margin == other.Margin && Padding == other.Padding;
  }
}
