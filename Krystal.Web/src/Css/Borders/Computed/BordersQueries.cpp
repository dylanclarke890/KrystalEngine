#include "Krystal.Web/Css/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle.hpp"

namespace krys::web::css::computed
{
  bool HasBorder(const RenderStyle &style) noexcept
  {
    return style.BorderTop().NonZero() || style.BorderRight().NonZero() || style.BorderBottom().NonZero()
           || style.BorderLeft().NonZero();
  }

  bool HasVisibleBorder(const RenderStyle &style) noexcept
  {
    return style.BorderTop().IsVisible() || style.BorderRight().IsVisible()
           || style.BorderBottom().IsVisible() || style.BorderLeft().IsVisible();
  }

  bool HasVisibleBorderDecoration(const RenderStyle &style) noexcept
  {
    return HasVisibleBorder(style) || !style.BorderImageSource().IsNone();
  }

  bool HasBorderRadius(const RenderStyle &style) noexcept
  {
    return style.BorderRadii().AnyOf(
      [](const auto &corner) { return !corner->Width().IsKnownZero() && !corner->Height().IsKnownZero(); });
  }

  bool HasExplicitlySetBorderRadius(const RenderStyle &style) noexcept
  {
    return style.HasExplicitlySetBorderTopLeftRadius() || style.HasExplicitlySetBorderTopRightRadius()
           || style.HasExplicitlySetBorderBottomRightRadius()
           || style.HasExplicitlySetBorderBottomLeftRadius();
  }

  bool HasBorderImageOutsets(const RenderStyle &style) noexcept
  {
    return !style.BorderImageSource().IsNone() && !style.BorderImageOutset().IsZero();
  }
}
