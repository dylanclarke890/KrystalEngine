#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Masking/Computed/MaskingQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"

namespace krys::web::css::used
{
  bool HasStackingContextProperty(const ComputedStyle &style) noexcept
  {
    // FIXME: A hidden backface in a 3D context counts as a transform with the backface visibility
    // interoperability setting (off by default).
    return style.Position() == computed::PositionType::Fixed
           || style.Position() == computed::PositionType::Sticky || !style.Opacity().IsOpaque()
           || computed::HasTransformRelatedProperty(style) || computed::HasMask(style)
           || !style.ClipPath().IsNone() || !style.Filter().IsNone() || !style.BackdropFilter().IsNone()
           || style.MixBlendMode() != computed::MixBlendMode::Normal
           || style.Isolation() != computed::Isolation::Auto || style.WillChange().CanCreateStackingContext();
  }

  computed::ZIndex ZIndex(const ComputedStyle &style, const ComputedStyle &parentBoxStyle,
                          bool isRootOrTopLayer) noexcept
  {
    bool applies = style.Position() != computed::PositionType::Static
                   || computed::IsFlexOrGridContainer(parentBoxStyle.Display());
    if (applies && !style.SpecifiedZIndex().IsAuto())
    {
      return style.SpecifiedZIndex();
    }
    if (isRootOrTopLayer || HasStackingContextProperty(style))
    {
      return 0;
    }
    return keywords::Auto {};
  }
}
