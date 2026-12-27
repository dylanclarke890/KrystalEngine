#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Region.hpp"

namespace krys::web
{
  class Node;

  /// @brief What of a view shows something else than when it was last painted: all of it until it's known.
  class ChangedArea
  {
  public:
    /// @brief A part of it that only some of what's painted there has changed in.
    struct Part
    {
      /// @brief The node whose box may have a layer of its own that it's in, or null if it's in none.
      WeakPtr<Node> Owner;
      bool HasOwner {false};
      krys::Region Region;
    };

  private:
    bool _isAll {true};
    Region _region;
    /// @brief What anything painted in may have changed.
    krys::Region _anywhere;
    List<Part> _parts;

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

    /// @brief Of that, where anything painted may be different, whichever layer it's in.
    KRYS_NODISCARD const krys::Region &Anywhere() const noexcept
    {
      return _anywhere;
    }

    /// @brief The rest of it.
    KRYS_NODISCARD const List<Part> &Parts() const noexcept
    {
      return _parts;
    }

    void AddAll() noexcept
    {
      _isAll = true;
      _region = {};
      _anywhere = {};
      _parts.clear();
    }

    void Add(const RectI &rect) noexcept
    {
      if (!_isAll && !rect.IsEmpty())
      {
        _region.Unite(krys::Region(rect));
        _anywhere.Unite(krys::Region(rect));
      }
    }

    /// @brief Adds @p rect, where only what's in the layer of @p owner 's box has changed, if that has one of
    /// its own, or if it's null what's in none.
    void AddIn(const RectI &rect, Node *owner) noexcept;
  };
}
