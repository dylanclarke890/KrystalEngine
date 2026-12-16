#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleBoxData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleBoxData::StyleBoxData() noexcept
      : BoxDecorationBreak(ToUnderlying(css::computed::InitialBoxDecorationBreak())),
        BoxSizing(ToUnderlying(css::computed::InitialBoxSizing())),
        VerticalAlign(css::computed::InitialVerticalAlign()),
        SpecifiedZIndex(css::computed::InitialSpecifiedZIndex()), Height(css::computed::InitialHeight()),
        MaxHeight(css::computed::InitialMaxHeight()), MaxWidth(css::computed::InitialMaxWidth()),
        MinHeight(css::computed::InitialMinHeight()), MinWidth(css::computed::InitialMinWidth()),
        Width(css::computed::InitialWidth()), UsedZIndex(css::used::InitialZIndex())
  {
  }

  StyleBoxData::StyleBoxData(const StyleBoxData &other) noexcept
      : RefCounted(), BoxDecorationBreak(other.BoxDecorationBreak), BoxSizing(other.BoxSizing),
        VerticalAlign(other.VerticalAlign), SpecifiedZIndex(other.SpecifiedZIndex), Height(other.Height),
        MaxHeight(other.MaxHeight), MaxWidth(other.MaxWidth), MinHeight(other.MinHeight),
        MinWidth(other.MinWidth), Width(other.Width), UsedZIndex(other.UsedZIndex)
  {
  }

  Ref<StyleBoxData> StyleBoxData::Create() noexcept
  {
    return AdoptRef(*new StyleBoxData);
  }

  Ref<StyleBoxData> StyleBoxData::Copy() const noexcept
  {
    return AdoptRef(*new StyleBoxData(*this));
  }

  bool StyleBoxData::operator==(const StyleBoxData &other) const noexcept
  {
    return BoxDecorationBreak == other.BoxDecorationBreak && BoxSizing == other.BoxSizing
           && VerticalAlign == other.VerticalAlign && SpecifiedZIndex == other.SpecifiedZIndex
           && Height == other.Height && MaxHeight == other.MaxHeight && MaxWidth == other.MaxWidth
           && MinHeight == other.MinHeight && MinWidth == other.MinWidth && Width == other.Width
           && UsedZIndex == other.UsedZIndex;
  }
}
