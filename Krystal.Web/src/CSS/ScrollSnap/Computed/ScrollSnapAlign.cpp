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
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/ScrollSnap/Computed/ScrollSnapAlign.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/ScrollSnap/Specified/ScrollSnapAlign.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD computed::ScrollSnapAxisAlignType
      ScrollSnapAxisAlignOf(const specified::ScrollSnapAxisAlign &align) noexcept
    {
      using Type = computed::ScrollSnapAxisAlignType;
      return krys::SwitchOn(
        align, [](keywords::None) { return Type::None; }, [](keywords::Start) { return Type::Start; },
        [](keywords::End) { return Type::End; }, [](keywords::Center) { return Type::Center; });
    }

    KRYS_NODISCARD specified::ScrollSnapAxisAlign
      SpecifiedScrollSnapAxisAlign(computed::ScrollSnapAxisAlignType align) noexcept
    {
      switch (align)
      {
        case computed::ScrollSnapAxisAlignType::None:   return keywords::None {};
        case computed::ScrollSnapAxisAlignType::Start:  return keywords::Start {};
        case computed::ScrollSnapAxisAlignType::Center: return keywords::Center {};
        case computed::ScrollSnapAxisAlignType::End:    return keywords::End {};
      }
      std::unreachable();
    }
  }
}

namespace krys::web::css::traits
{
  computed::ScrollSnapAlign
    ToComputed<computed::ScrollSnapAlign>::operator()(const specified::ScrollSnapAlign &value) noexcept
  {
    return {ScrollSnapAxisAlignOf(GetPart<0>(value)), ScrollSnapAxisAlignOf(GetPart<1>(value))};
  }
}
