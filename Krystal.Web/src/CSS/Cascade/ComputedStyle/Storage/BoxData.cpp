#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/BoxData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  BoxData::BoxData() noexcept
      : BoxDecorationBreak(ToUnderlying(css::computed::InitialBoxDecorationBreak())),
        BoxSizing(ToUnderlying(css::computed::InitialBoxSizing())),
        VerticalAlign(css::computed::InitialVerticalAlign()),
        SpecifiedZIndex(css::computed::InitialSpecifiedZIndex()), Height(css::computed::InitialHeight()),
        MaxHeight(css::computed::InitialMaxHeight()), MaxWidth(css::computed::InitialMaxWidth()),
        MinHeight(css::computed::InitialMinHeight()), MinWidth(css::computed::InitialMinWidth()),
        Width(css::computed::InitialWidth()), UsedZIndex(css::used::InitialZIndex())
  {
  }

  BoxData::BoxData(const BoxData &other) noexcept
      : RefCounted(), BoxDecorationBreak(other.BoxDecorationBreak), BoxSizing(other.BoxSizing),
        VerticalAlign(other.VerticalAlign), SpecifiedZIndex(other.SpecifiedZIndex), Height(other.Height),
        MaxHeight(other.MaxHeight), MaxWidth(other.MaxWidth), MinHeight(other.MinHeight),
        MinWidth(other.MinWidth), Width(other.Width), UsedZIndex(other.UsedZIndex)
  {
  }

  Ref<BoxData> BoxData::Create() noexcept
  {
    return AdoptRef(*new BoxData);
  }

  Ref<BoxData> BoxData::Copy() const noexcept
  {
    return AdoptRef(*new BoxData(*this));
  }

  bool BoxData::operator==(const BoxData &other) const noexcept
  {
    return BoxDecorationBreak == other.BoxDecorationBreak && BoxSizing == other.BoxSizing
           && VerticalAlign == other.VerticalAlign && SpecifiedZIndex == other.SpecifiedZIndex
           && Height == other.Height && MaxHeight == other.MaxHeight && MaxWidth == other.MaxWidth
           && MinHeight == other.MinHeight && MinWidth == other.MinWidth && Width == other.Width
           && UsedZIndex == other.UsedZIndex;
  }
}
