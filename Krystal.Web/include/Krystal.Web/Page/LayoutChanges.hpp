#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutRect.hpp"

namespace krys::web
{
  class Node;

  /// @brief Where all that a page paints was, before all of it is laid out again: what's then painted
  /// otherwise is found by where it is.
  class LayoutPlaces
  {
  public:
    /// @brief What to do with what's found.
    struct Changes
    {
      /// @brief Given a rectangle in the root's fragment that what's in no box's own layer has changed in.
      const Func<void(const LayoutRect &)> &AddArea;

      /// @brief Given a node whose box's own layer has something else in it or has moved, or null if what's
      /// in none has, where it isn't known.
      const Func<void(Node *)> &AddLayer;
    };

  private:
    struct Place
    {
      /// @brief The box's node, which is only compared as it may be gone, or null if it has none.
      const void *Of {nullptr};
      /// @brief Which place is the first after those in it.
      size_t End {0};
      /// @brief Which of the owners' layers it's in, if it's in one's.
      Maybe<size_t> Owner {};
      LayoutRect Rect;
      /// @brief Where it shows, or null if that isn't known.
      Maybe<LayoutRect> Shown {};
      bool IsLayer {false};
      bool IsFound {false};
    };

    /// @brief In the order that they're laid out, each before what's in it.
    List<Place> _places;
    List<WeakPtr<Node>> _owners;
    /// @brief The first of each node's, or `Repeated` if it has more.
    HashMap<const void *, size_t> _byNode;

  public:
    /// @brief Takes the places of what's in @p root. What's laid out from here on is new.
    explicit LayoutPlaces(const layout::BoxFragment &root) noexcept;

    /// @brief Finds what of @p root, laid out since, is painted otherwise than it was. Nodes are still marked
    /// with what had it laid out.
    void FindChanges(const layout::BoxFragment &root, const Changes &changes) noexcept;

  private:
    struct Around;
    struct Finder;

    void Add(const layout::BoxFragment &fragment, const Around &around) noexcept;
  };
}
