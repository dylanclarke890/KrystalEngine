#include "Krystal.Web/Css/Borders/Computed/BordersQueries.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web::css::computed
{
  bool HasBorder(const ComputedStyle &style) noexcept
  {
    return style.BorderTop().NonZero() || style.BorderRight().NonZero() || style.BorderBottom().NonZero()
           || style.BorderLeft().NonZero();
  }

  bool HasVisibleBorder(const ComputedStyle &style) noexcept
  {
    return style.BorderTop().IsVisible() || style.BorderRight().IsVisible()
           || style.BorderBottom().IsVisible() || style.BorderLeft().IsVisible();
  }

  bool HasVisibleBorderDecoration(const ComputedStyle &style) noexcept
  {
    return HasVisibleBorder(style) || !style.BorderImageSource().IsNone();
  }

  bool HasBorderRadius(const ComputedStyle &style) noexcept
  {
    return style.BorderRadii().AnyOf(
      [](const auto &corner) { return !corner->Width().IsKnownZero() && !corner->Height().IsKnownZero(); });
  }

  bool HasExplicitlySetBorderRadius(const ComputedStyle &style) noexcept
  {
    return style.HasExplicitlySetBorderTopLeftRadius() || style.HasExplicitlySetBorderTopRightRadius()
           || style.HasExplicitlySetBorderBottomRightRadius()
           || style.HasExplicitlySetBorderBottomLeftRadius();
  }

  bool HasBorderImageOutsets(const ComputedStyle &style) noexcept
  {
    return !style.BorderImageSource().IsNone() && !style.BorderImageOutset().IsZero();
  }
}
