#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/BackgroundData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  BackgroundData::BackgroundData() noexcept
      : BackgroundColor(css::computed::InitialBackgroundColor()), Background(css::keywords::None {}),
        Outline(OutlineValues {.OutlineColor = css::computed::InitialOutlineColor(),
                               .OutlineOffset = css::computed::InitialOutlineOffset(),
                               .OutlineStyle = ToUnderlying(css::computed::InitialOutlineStyle()),
                               .OutlineWidth = css::computed::InitialOutlineWidth()})
  {
  }

  BackgroundData::BackgroundData(const BackgroundData &other) noexcept
      : RefCounted(), BackgroundColor(other.BackgroundColor), Background(other.Background),
        Outline(other.Outline)
  {
  }

  Ref<BackgroundData> BackgroundData::Create() noexcept
  {
    return AdoptRef(*new BackgroundData);
  }

  Ref<BackgroundData> BackgroundData::Copy() const noexcept
  {
    return AdoptRef(*new BackgroundData(*this));
  }

  bool BackgroundData::operator==(const BackgroundData &other) const noexcept
  {
    return BackgroundColor == other.BackgroundColor && Background == other.Background
           && Outline == other.Outline;
  }
}
