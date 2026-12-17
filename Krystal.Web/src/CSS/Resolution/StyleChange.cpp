/*
 * Copyright (C) 2013, 2016 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Resolution/StyleChange.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"

namespace krys::web::css
{
  EnumSet<StyleChange> DetermineChanges(const ComputedStyle &s1, const ComputedStyle &s2) noexcept
  {
    EnumSet<StyleChange> result;

    if (!s1.NonInheritedEqual(s2))
    {
      result.Add(StyleChange::NonInherited);
    }
    if (!s1.InheritedEqual(s2))
    {
      result.Add(StyleChange::Inherited);
    }
    if (!s1.InheritedEqualFastPath(s2))
    {
      result.Add(StyleChange::InheritedFastPath);
    }

    if (!s1.DescendantAffectingNonInheritedPropertiesEqual(s2))
    {
      result.Add(StyleChange::Inherited);
    }

    // We just detach if a renderer acquires or loses a column-span, since spanning elements
    // typically won't contain much content.
    auto columnSpanNeedsNewRenderer = [&]
    {
      if (!s1.ColumnSpanEqual(s2))
      {
        return true;
      }
      if (s1.ColumnSpan() != computed::ColumnSpan::All)
      {
        return false;
      }
      // Spanning in ignored for floating and out-of-flow boxes.
      return (s1.UsedFloat() != css::computed::Float::None) != (s2.UsedFloat() != css::computed::Float::None)
             || css::computed::IsOutOfFlow(s1.Position()) != css::computed::IsOutOfFlow(s2.Position());
    };

    auto needsRendererUpdate = [&]
    {
      if (s1.Display() != s2.Display())
      {
        return true;
      }
      if (s1.HasPseudoStyle(css::PseudoElementType::FirstLetter)
          != s2.HasPseudoStyle(css::PseudoElementType::FirstLetter))
      {
        return true;
      }
      if (columnSpanNeedsNewRenderer())
      {
        return true;
      }
      // When text-combine is on, we use RenderCombineText, otherwise RenderText.
      // @see https://bugs.webkit.org/show_bug.cgi?id=55069
      if ((s1.TextCombine() != css::computed::TextCombineUpright::None)
          != (s2.TextCombine() != css::computed::TextCombineUpright::None))
      {
        return true;
      }
      if (s1.Content() != s2.Content())
      {
        return true;
      }
      return false;
    };

    if (needsRendererUpdate())
    {
      result.Add(StyleChange::Renderer);
    }

    // Query container changes affect descendant style.
    if (!s1.ContainerTypeAndNamesEqual(s2))
    {
      result.Add(StyleChange::Container);
    }

    return result;
  }
}
