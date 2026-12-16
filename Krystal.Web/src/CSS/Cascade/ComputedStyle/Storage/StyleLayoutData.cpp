#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleLayoutData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleLayoutData::StyleLayoutData() noexcept
      : Cx(css::computed::InitialCx()), Cy(css::computed::InitialCy()), D(css::computed::InitialD()),
        R(css::computed::InitialR()), Rx(css::computed::InitialRx()), Ry(css::computed::InitialRy()),
        X(css::computed::InitialX()), Y(css::computed::InitialY())
  {
  }

  StyleLayoutData::StyleLayoutData(const StyleLayoutData &other) noexcept
      : RefCounted(), Cx(other.Cx), Cy(other.Cy), D(other.D), R(other.R), Rx(other.Rx), Ry(other.Ry),
        X(other.X), Y(other.Y)
  {
  }

  Ref<StyleLayoutData> StyleLayoutData::Create() noexcept
  {
    return AdoptRef(*new StyleLayoutData);
  }

  Ref<StyleLayoutData> StyleLayoutData::Copy() const noexcept
  {
    return AdoptRef(*new StyleLayoutData(*this));
  }

  bool StyleLayoutData::operator==(const StyleLayoutData &other) const noexcept
  {
    return Cx == other.Cx && Cy == other.Cy && D == other.D && R == other.R && Rx == other.Rx
           && Ry == other.Ry && X == other.X && Y == other.Y;
  }
}
