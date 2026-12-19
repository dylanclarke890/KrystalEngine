#pragma once

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/SVG/PathData.hpp"
#include "Krystal.Web/SVG/Properties/SVGProperty.hpp"

namespace krys::web::svg
{
  /// @brief The path data a `<path>` element's `d` attribute reflects, which an animation of `d`
  /// interpolates.
  /// @note It has no DOM interface: SVG 2 removed `SVGPathSegList`.
  class PathDataProperty final : public SVGProperty
  {
  private:
    PathData _value;

  public:
    KRYS_NODISCARD static Ref<PathDataProperty> Create(SVGPropertyOwner *owner,
                                                       SVGPropertyAccess access) noexcept
    {
      return AdoptRef(*new PathDataProperty(owner, access));
    }

    KRYS_NODISCARD static Ref<PathDataProperty> Create(const PathDataProperty &other,
                                                       SVGPropertyAccess access) noexcept
    {
      return AdoptRef(*new PathDataProperty(other._owner, access, other._value));
    }

    PathDataProperty &operator=(const PathDataProperty &other) noexcept
    {
      _value = other._value;
      return *this;
    }

    KRYS_NODISCARD const PathData &Value() const noexcept
    {
      return _value;
    }

    KRYS_NODISCARD PathData &Value() noexcept
    {
      return _value;
    }

    /// @brief Parses @p string as path data: up to the first error, or nothing if it's empty.
    /// @return Whether the whole string was path data.
    bool Parse(DOMStringView string) noexcept
    {
      return PathData::Parse(string, _value);
    }

    KRYS_NODISCARD DOMString ValueAsString() const noexcept override
    {
      return _value.ToString();
    }

  private:
    PathDataProperty(SVGPropertyOwner *owner, SVGPropertyAccess access, PathData value = {}) noexcept
        : SVGProperty(owner, access), _value(krys::move(value))
    {
    }
  };
}
