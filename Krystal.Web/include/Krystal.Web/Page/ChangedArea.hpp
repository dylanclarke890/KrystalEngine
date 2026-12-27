#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Region.hpp"

namespace krys::web
{
  /// @brief What of a view shows something else than when it was last painted: all of it until it's known.
  class ChangedArea
  {
  private:
    bool _isAll {true};
    Region _region;

  public:
    /// @brief That of a view that shows what it did.
    KRYS_NODISCARD static ChangedArea None() noexcept
    {
      auto area = ChangedArea {};
      area._isAll = false;
      return area;
    }

    /// @brief Whether anything in the view may be different.
    KRYS_NODISCARD bool IsAll() const noexcept
    {
      return _isAll;
    }

    /// @brief What may be different, in the view's coordinates, if that isn't all of it.
    KRYS_NODISCARD const krys::Region &Region() const noexcept
    {
      return _region;
    }

    void AddAll() noexcept
    {
      _isAll = true;
      _region = {};
    }

    void Add(const RectI &rect) noexcept
    {
      if (!_isAll && !rect.IsEmpty())
      {
        _region.Unite(krys::Region(rect));
      }
    }
  };
}
