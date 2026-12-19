#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include <cmath>
#include <utility>

namespace krys::web
{
  class SVGElement;

  /// @brief How attributes of type @p T parse (`FromString`, falling back to the initial value) and serialise
  /// (`ToString`), for reflecting and animating them.
  template <typename T>
  struct SVGPropertyTraits
  {
  };

  template <>
  struct SVGPropertyTraits<bool>
  {
    KRYS_NODISCARD static bool InitialValue() noexcept
    {
      return false;
    }

    KRYS_NODISCARD static bool FromString(SVGElement &, DOMStringView string) noexcept
    {
      return string == u8"true";
    }

    KRYS_NODISCARD static DOMString ToString(bool value) noexcept
    {
      return value ? u8"true" : u8"false";
    }
  };

  /// @brief A `<color>`, with `currentcolor` the element's `color`.
  template <>
  struct SVGPropertyTraits<Colour>
  {
    KRYS_NODISCARD static Colour InitialValue() noexcept
    {
      return {};
    }

    KRYS_NODISCARD static Colour FromString(SVGElement &element, DOMStringView string) noexcept;

    KRYS_NODISCARD static DOMString ToString(const Colour &value) noexcept;
  };

  template <>
  struct SVGPropertyTraits<int32>
  {
    KRYS_NODISCARD static int32 InitialValue() noexcept
    {
      return 0;
    }

    KRYS_NODISCARD static int32 FromString(SVGElement &, DOMStringView string) noexcept;

    KRYS_NODISCARD static DOMString ToString(int32 value) noexcept
    {
      StringBuilder builder;
      builder.Append(value);
      return krys::move(builder).ToString();
    }
  };

  /// @brief An `<number-optional-number>` of integers, as `order` takes them: the numbers rounded.
  template <>
  struct SVGPropertyTraits<std::pair<int32, int32>>
  {
    KRYS_NODISCARD static std::pair<int32, int32> InitialValue() noexcept
    {
      return {};
    }

    KRYS_NODISCARD static std::pair<int32, int32> FromString(SVGElement &, DOMStringView string) noexcept
    {
      auto numbers = svg::ParseNumberOptionalNumber(string);
      if (!numbers)
      {
        return {};
      }
      return {static_cast<int32>(std::round(numbers->first)),
              static_cast<int32>(std::round(numbers->second))};
    }
  };

  template <>
  struct SVGPropertyTraits<float>
  {
    KRYS_NODISCARD static float InitialValue() noexcept
    {
      return 0;
    }

    KRYS_NODISCARD static float FromString(SVGElement &, DOMStringView string) noexcept
    {
      return svg::ParseNumberFromString(string).value_or(0);
    }

    KRYS_NODISCARD static DOMString ToString(float value) noexcept
    {
      StringBuilder builder;
      builder.Append(value);
      return krys::move(builder).ToString();
    }
  };

  template <>
  struct SVGPropertyTraits<std::pair<float, float>>
  {
    KRYS_NODISCARD static std::pair<float, float> InitialValue() noexcept
    {
      return {};
    }

    KRYS_NODISCARD static std::pair<float, float> FromString(SVGElement &, DOMStringView string) noexcept
    {
      return svg::ParseNumberOptionalNumber(string).value_or(std::pair<float, float> {});
    }
  };

  template <>
  struct SVGPropertyTraits<PointF>
  {
    KRYS_NODISCARD static PointF InitialValue() noexcept
    {
      return {};
    }

    KRYS_NODISCARD static PointF FromString(SVGElement &, DOMStringView string) noexcept
    {
      return svg::ParsePoint(string).value_or(PointF {});
    }

    KRYS_NODISCARD static DOMString ToString(const PointF &value) noexcept
    {
      StringBuilder builder;
      builder.Append(value.X(), u8' ', value.Y());
      return krys::move(builder).ToString();
    }
  };

  /// @brief A rectangle as `viewBox` gives it: x, y, width and height.
  template <>
  struct SVGPropertyTraits<RectF>
  {
    KRYS_NODISCARD static RectF InitialValue() noexcept
    {
      return {};
    }

    KRYS_NODISCARD static RectF FromString(SVGElement &, DOMStringView string) noexcept
    {
      return svg::ParseRect(string).value_or(RectF {});
    }

    KRYS_NODISCARD static DOMString ToString(const RectF &value) noexcept
    {
      StringBuilder builder;
      builder.Append(value.X(), u8' ', value.Y(), u8' ', value.Width(), u8' ', value.Height());
      return krys::move(builder).ToString();
    }
  };

  template <>
  struct SVGPropertyTraits<DOMString>
  {
    KRYS_NODISCARD static DOMString InitialValue() noexcept
    {
      return {};
    }

    KRYS_NODISCARD static DOMString FromString(SVGElement &, DOMStringView string) noexcept
    {
      return DOMString {string};
    }

    KRYS_NODISCARD static DOMString ToString(DOMStringView string) noexcept
    {
      return DOMString {string};
    }
  };
}
