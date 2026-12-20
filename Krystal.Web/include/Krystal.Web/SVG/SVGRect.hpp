#pragma once

#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/SVG/Properties/PropertyTraits.hpp"
#include "Krystal.Web/SVG/Properties/ValueProperty.hpp"

namespace krys::web
{
  /// @brief The alias of `DOMRect` SVG's interfaces use (`viewBox.baseVal`, `createSVGRect()`): a rectangle
  /// that can be read only or reflect an attribute.
  /// @see https://svgwg.org/svg2-draft/types.html#InterfaceSVGAnimatedRect
  class SVGRect : public svg::ValueProperty<RectF>
  {
    using Base = svg::ValueProperty<RectF>;
    using Base::_value;
    using Base::Base;

  public:
    KRYS_NODISCARD static Ref<SVGRect> Create(const RectF &value = {}) noexcept
    {
      return AdoptRef(*new SVGRect(value));
    }

    KRYS_NODISCARD static Ref<SVGRect> Create(svg::PropertyOwner *owner, svg::PropertyAccess access,
                                              const RectF &value = {}) noexcept
    {
      return AdoptRef(*new SVGRect(owner, access, value));
    }

    KRYS_NODISCARD float X() const noexcept
    {
      return _value.X();
    }

    ExceptionOr<void> SetX(float x) noexcept
    {
      return Change([&] { _value.SetX(x); });
    }

    KRYS_NODISCARD float Y() const noexcept
    {
      return _value.Y();
    }

    ExceptionOr<void> SetY(float y) noexcept
    {
      return Change([&] { _value.SetY(y); });
    }

    KRYS_NODISCARD float Width() const noexcept
    {
      return _value.Width();
    }

    ExceptionOr<void> SetWidth(float width) noexcept
    {
      return Change([&] { _value.SetWidth(width); });
    }

    KRYS_NODISCARD float Height() const noexcept
    {
      return _value.Height();
    }

    ExceptionOr<void> SetHeight(float height) noexcept
    {
      return Change([&] { _value.SetHeight(height); });
    }

    KRYS_NODISCARD DOMString ValueAsString() const noexcept override
    {
      return svg::PropertyTraits<RectF>::ToString(_value);
    }

  private:
    /// @brief Changes the rectangle with @p change and reserialises the attribute it reflects; a read only
    /// one throws instead.
    template <typename F>
    ExceptionOr<void> Change(F &&change) noexcept
    {
      if (IsReadOnly())
      {
        return Exception {ExceptionCode::NoModificationAllowedError};
      }
      std::forward<F>(change)();
      CommitChange();
      return {};
    }
  };
}
