#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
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
    bool _isRestyled {false};
    Region _region;
    /// @brief What anything painted in may have changed.
    krys::Region _anywhere;
    krys::Region _scrollbars;
    List<Part> _parts;
    /// @brief Where the part of each owner is in those. It may be gone, and another have its address since.
    HashMap<const Node *, size_t> _partOf;
    List<WeakPtr<Node>> _changedLayers;
    List<WeakPtr<Node>> _repaintedLayers;
    /// @brief Where each of them is in those, in the same way.
    HashMap<const Node *, size_t> _repaintedLayerOf;
    bool _repaintsUnlayered {false};
    List<WeakPtr<Node>> _scrolled;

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

    /// @brief Whether boxes have other styles, which may give them layers of their own or take those away.
    KRYS_NODISCARD bool IsRestyled() const noexcept
    {
      return _isRestyled;
    }

    void SetIsRestyled() noexcept
    {
      _isRestyled = true;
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

    /// @brief Where the view's own scrollbars have changed.
    KRYS_NODISCARD const krys::Region &Scrollbars() const noexcept
    {
      return _scrollbars;
    }

    /// @brief The rest of it.
    KRYS_NODISCARD const List<Part> &Parts() const noexcept
    {
      return _parts;
    }

    /// @brief The nodes whose boxes' own layers show what they did otherwise: moved, or fainter.
    KRYS_NODISCARD const List<WeakPtr<Node>> &ChangedLayers() const noexcept
    {
      return _changedLayers;
    }

    /// @brief Those of them whose layers all that's in is to be painted again in: they've moved on the page,
    /// or have something else in them.
    KRYS_NODISCARD const List<WeakPtr<Node>> &RepaintedLayers() const noexcept
    {
      return _repaintedLayers;
    }

    /// @brief Whether all that's in no box's own layer is to be painted again.
    KRYS_NODISCARD bool RepaintsUnlayered() const noexcept
    {
      return _repaintsUnlayered;
    }

    /// @brief Adds that the layer of @p owner 's box is to be painted again, or if it's null, all that's in
    /// no box's own: something has changed in it, but where isn't known.
    void AddRepaintedLayer(Node *owner) noexcept;

    void AddAll() noexcept
    {
      _isAll = true;
      _region = {};
      _anywhere = {};
      _scrollbars = {};
      _parts.clear();
      _partOf.clear();
      _changedLayers.clear();
      _repaintedLayers.clear();
      _repaintedLayerOf.clear();
      _scrolled.clear();
    }

    void Add(const RectI &rect) noexcept
    {
      if (!_isAll && !rect.IsEmpty())
      {
        _region.Unite(krys::Region(rect));
        _anywhere.Unite(krys::Region(rect));
      }
    }

    /// @brief Adds where what's been added is now if it was on the page, which has since been scrolled so
    /// that what's on it has moved @p by.
    void AddMoved(const SizeI &by) noexcept;

    /// @brief Adds @p rect, where one of the view's own scrollbars is, which is beside the page.
    void AddScrollbar(const RectI &rect) noexcept
    {
      if (!_isAll && !rect.IsEmpty())
      {
        _region.Unite(krys::Region(rect));
        _scrollbars.Unite(krys::Region(rect));
      }
    }

    /// @brief The elements whose content has only been scrolled, which layers may do.
    KRYS_NODISCARD const List<WeakPtr<Node>> &Scrolled() const noexcept
    {
      return _scrolled;
    }

    /// @brief Adds that what's in @p scroller has only been scrolled, and so its scrollbars have changed.
    void AddScrolled(Node &scroller) noexcept;

    /// @brief Adds @p rect, where only what's in the layer of @p owner 's box has changed, if that has one of
    /// its own, or if it's null what's in none.
    void AddIn(const RectI &rect, Node *owner) noexcept;

    /// @brief Adds that the layer of @p owner 's box, if it has one of its own, shows it otherwise.
    void AddLayer(Node &owner) noexcept;
  };
}
