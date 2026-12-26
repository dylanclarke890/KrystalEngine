#pragma once

#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/BlockFlow.hpp"
#include "Krystal.Web/CSS/Display/Computed/Display.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"

namespace krys::web::layout
{
  /// @brief What's kept on a flex or grid item of how it was laid out, until something in it changes: nothing
  /// around it decides that but what's here with it.
  struct KeptLayout
  {
    /// @brief How it came out when it was laid out so wide, in a container of that kind.
    struct Item
    {
      LayoutUnit ContainingBlockWidth;
      Maybe<LayoutUnit> ContentWidth;
      css::computed::Display ContainerDisplay;
      LaidOutBlockBox LaidOut;
    };

    /// @brief How it last came out with its height left to its content.
    Maybe<Item> LaidOutItem;

    /// @brief How it last came out with a height it was given other than that, as when it's stretched, and
    /// that height.
    Maybe<Item> StretchedItem;
    LayoutUnit StretchedHeight;

    /// @brief How narrow and how wide its content can be.
    Maybe<IntrinsicWidths> ContentWidths;

    /// @brief Whether it may be laid out by its height, or by what else is around it: if so, none of the rest
    /// is kept.
    Maybe<bool> MayDependOnHeight;
  };
}
