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

#include "Krystal.Web/Css/Contain/Computed/Contain.hpp"

#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Contain/Specified/Contain.hpp"

namespace krys::web::css::computed
{
  Contain UsedContain(Contain contain, ContainerType containerType) noexcept
  {
    switch (containerType)
    {
      case ContainerType::Normal:     break;
      // `size` and `inline-size` apply style containment, and size containment in their axes.
      case ContainerType::Size:       contain.Add({ContainValue::Style, ContainValue::Size}); break;
      case ContainerType::InlineSize: contain.Add({ContainValue::Style, ContainValue::InlineSize}); break;
    }
    return contain;
  }
}

namespace krys::web::css::traits
{
  computed::Contain ToComputed<computed::Contain>::operator()(const specified::Contain &value) noexcept
  {
    using computed::ContainValue;
    return krys::SwitchOn(
      value.Value,
      [](const specified::ContainKeywords &combination) -> computed::Contain
      {
        computed::Contain::Set result;
        if (combination.Size)
        {
          result->Add(krys::SwitchOn(
            *combination.Size, [](keywords::Size) { return ContainValue::Size; },
            [](keywords::InlineSize) { return ContainValue::InlineSize; }));
        }
        if (combination.Layout)
        {
          result->Add(ContainValue::Layout);
        }
        if (combination.Style)
        {
          result->Add(ContainValue::Style);
        }
        if (combination.Paint)
        {
          result->Add(ContainValue::Paint);
        }
        return result;
      },
      [](auto keyword) -> computed::Contain { return keyword; });
  }
}
