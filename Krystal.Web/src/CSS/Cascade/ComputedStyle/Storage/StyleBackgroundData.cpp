#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleBackgroundData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleBackgroundData::StyleBackgroundData() noexcept
      : BackgroundColor(css::computed::InitialBackgroundColor()), Background(css::keywords::None {}),
        Outline(OutlineValues {.OutlineColor = css::computed::InitialOutlineColor(),
                               .OutlineOffset = css::computed::InitialOutlineOffset(),
                               .OutlineStyle = ToUnderlying(css::computed::InitialOutlineStyle()),
                               .OutlineWidth = css::computed::InitialOutlineWidth()})
  {
  }

  StyleBackgroundData::StyleBackgroundData(const StyleBackgroundData &other) noexcept
      : RefCounted(), BackgroundColor(other.BackgroundColor), Background(other.Background),
        Outline(other.Outline)
  {
  }

  Ref<StyleBackgroundData> StyleBackgroundData::Create() noexcept
  {
    return AdoptRef(*new StyleBackgroundData);
  }

  Ref<StyleBackgroundData> StyleBackgroundData::Copy() const noexcept
  {
    return AdoptRef(*new StyleBackgroundData(*this));
  }

  bool StyleBackgroundData::operator==(const StyleBackgroundData &other) const noexcept
  {
    return BackgroundColor == other.BackgroundColor && Background == other.Background
           && Outline == other.Outline;
  }
}
