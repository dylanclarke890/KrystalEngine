#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/LayoutData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  LayoutData::LayoutData() noexcept
      : Cx(css::computed::InitialCx()), Cy(css::computed::InitialCy()), D(css::computed::InitialD()),
        R(css::computed::InitialR()), Rx(css::computed::InitialRx()), Ry(css::computed::InitialRy()),
        X(css::computed::InitialX()), Y(css::computed::InitialY())
  {
  }

  LayoutData::LayoutData(const LayoutData &other) noexcept
      : RefCounted(), Cx(other.Cx), Cy(other.Cy), D(other.D), R(other.R), Rx(other.Rx), Ry(other.Ry),
        X(other.X), Y(other.Y)
  {
  }

  Ref<LayoutData> LayoutData::Create() noexcept
  {
    return AdoptRef(*new LayoutData);
  }

  Ref<LayoutData> LayoutData::Copy() const noexcept
  {
    return AdoptRef(*new LayoutData(*this));
  }

  bool LayoutData::operator==(const LayoutData &other) const noexcept
  {
    return Cx == other.Cx && Cy == other.Cy && D == other.D && R == other.R && Rx == other.Rx
           && Ry == other.Ry && X == other.X && Y == other.Y;
  }
}
