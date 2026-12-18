/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/AnchorPosition/Computed/NameScope.hpp"
#include "Krystal.Core/Containers/ListHashSet.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/AnchorPosition/Specified/AnchorScope.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/ScrollAnimations/Specified/TimelineScope.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::traits
{
  namespace
  {
    using SpecifiedNameScope =
      specified::OneOf<keywords::None, keywords::All, CommaSeparated<SmallList<DashedIdentifier, 0>>>;

    KRYS_NODISCARD computed::NameScope ComputedNameScope(const SpecifiedNameScope &value,
                                                         const ComputationContext &context) noexcept
    {
      return krys::SwitchOn(
        value, [](keywords::None) -> computed::NameScope { return keywords::None {}; },
        [&](keywords::All) -> computed::NameScope { return {keywords::All {}, context.StyleScopeOrdinal()}; },
        [&](const CommaSeparated<SmallList<DashedIdentifier, 0>> &names) -> computed::NameScope
        {
          CommaSeparated<ListHashSet<CustomIdentifier>> set;
          for (const auto &name : names)
          {
            set->insert(name);
          }
          return {krys::move(set), context.StyleScopeOrdinal()};
        });
    }
  }

  computed::NameScope ToComputed<computed::NameScope>::operator()(const specified::AnchorScope &value,
                                                                  const ComputationContext &context) noexcept
  {
    return ComputedNameScope(value, context);
  }

  computed::NameScope ToComputed<computed::NameScope>::operator()(const specified::TimelineScope &value,
                                                                  const ComputationContext &context) noexcept
  {
    return ComputedNameScope(value, context);
  }
}
