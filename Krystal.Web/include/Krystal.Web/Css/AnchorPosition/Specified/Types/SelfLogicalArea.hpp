#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/PhysicalArea.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/SelfLogicalAreaBlock.hpp"
#include "Krystal.Web/Css/AnchorPosition/Specified/Types/SelfLogicalAreaInline.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/AnyOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"

namespace krys::web::css::specified
{
  /// @brief An area given by the box's own logical axes.
  struct SelfLogicalArea : AnyOf<SelfLogicalAreaBlock, SelfLogicalAreaInline>
  {
    using AnyOf::AnyOf;

    KRYS_NODISCARD constexpr const Maybe<SelfLogicalAreaBlock> &Block() const noexcept
    {
      return Get<0>();
    }

    KRYS_NODISCARD constexpr const Maybe<SelfLogicalAreaInline> &Inline() const noexcept
    {
      return Get<1>();
    }
  };
}

namespace krys::web::css::traits
{
  /// @copydoc Serialise<specified::PhysicalArea>
  template <>
  struct Serialise<specified::SelfLogicalArea>
  {
    void operator()(StringBuilder &, const specified::SelfLogicalArea &) noexcept;
  };
}
