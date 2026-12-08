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

#include "Krystal.Web/Css/Text/Computed/TextAlignLast.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

#include "Krystal.Web/Css/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Properties/KeywordValues.hpp"
#include "Krystal.Web/Css/Values/Internals/KeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Internals/SpecifiedKeyword.hpp"

namespace krys::web::css
{
  computed::TextAlignLast
    ToComputed<computed::TextAlignLast>::operator()(const specified::TextAlignLastKeyword &value,
                                                    const style::BuilderState &state) noexcept
  {
    auto keyword = SpecifiedKeyword(value);
    if (keyword == ValueId::MatchParent)
    {
      auto &parentStyle = state.ParentStyle();

      if (parentStyle.TextAlignLast() == computed::TextAlignLast::Start)
      {
        return parentStyle.GetWritingMode().IsBidiLTR() ? computed::TextAlignLast::Left
                                                        : computed::TextAlignLast::Right;
      }
      if (parentStyle.TextAlignLast() == computed::TextAlignLast::End)
      {
        return parentStyle.GetWritingMode().IsBidiLTR() ? computed::TextAlignLast::Right
                                                        : computed::TextAlignLast::Left;
      }
      return parentStyle.TextAlignLast();
    }

    return FromValueId<computed::TextAlignLast>(keyword);
  }
}
