/*
 * Copyright (C) 2011 Nokia Inc. All rights reserved.
 * Copyright (C) 2012 Google Inc. All rights reserved.
 * Copyright (C) 2013, 2017 Apple Inc. All rights reserved.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "Krystal.Web/Rendering/GeneratedContent/RenderQuote.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Content/Computed/Content.hpp"
#include "Krystal.Web/CSS/Content/Computed/Quotes.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Rendering/RenderTextFragment.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Updating/RenderTreeBuilder.hpp"
#include <array>
#include <compare>
#include <string>
#include <string_view>

namespace krys::web
{
  RenderQuote::RenderQuote(Document &document, css::ComputedStyle &&style,
                           css::computed::QuoteType quote) noexcept
      : RenderInline(Type::Quote, document, krys::move(style)), _type(quote)
  {
    krys_debug_assert(IsRenderQuote());
  }

  // Do not add any code in below destructor. Add it to willBeDestroyed() instead.
  RenderQuote::~RenderQuote() noexcept = default;

  void RenderQuote::InsertedIntoTree() noexcept
  {
    RenderInline::InsertedIntoTree();
    View().SetHasQuotesNeedingUpdate(true);
  }

  void RenderQuote::WillBeRemovedFromTree() noexcept
  {
    View().SetHasQuotesNeedingUpdate(true);
    RenderInline::WillBeRemovedFromTree();
  }

  void RenderQuote::StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept
  {
    RenderInline::StyleDidChange(diff, oldStyle);
    if (diff >= css::StyleDifferenceResult::Layout)
    {
      _needsTextUpdate = true;
      View().SetHasQuotesNeedingUpdate(true);
    }
  }

  void RenderQuote::UpdateTextRenderer(RenderTreeBuilder &builder) noexcept
  {
    krys_debug_assert(GetDocument().InRenderTreeUpdate());
    auto text = ComputeText();
    if (_text == text)
    {
      return;
    }
    _text = text;
    if (auto *renderText = DynamicDowncast<RenderTextFragment>(LastChild()))
    {
      renderText->SetContentString(_text);
      return;
    }
    builder.Attach(*this, CreateRenderer<RenderTextFragment>(GetDocument(), _text));
  }

  utf8_string RenderQuote::ComputeText() const noexcept
  {
    return QuoteText(Style(), _type, _depth);
  }

  bool RenderQuote::IsOpen() const noexcept
  {
    switch (_type)
    {
      case css::computed::QuoteType::OpenQuote:
      case css::computed::QuoteType::NoOpenQuote:  return true;
      case css::computed::QuoteType::CloseQuote:
      case css::computed::QuoteType::NoCloseQuote: return false;
    }
    krys_debug_assert(false);
    return false;
  }

  void RenderQuote::UpdateRenderer(RenderTreeBuilder &builder, RenderQuote *previousQuote) noexcept
  {
    krys_debug_assert(GetDocument().InRenderTreeUpdate());
    int32 depth = -1;
    if (previousQuote)
    {
      depth = previousQuote->_depth;
      if (previousQuote->IsOpen())
      {
        ++depth;
      }
    }

    if (!IsOpen())
    {
      --depth;
    }
    else if (depth < 0)
    {
      depth = 0;
    }

    if (_depth == depth && !_needsTextUpdate)
    {
      return;
    }

    _depth = depth;
    _needsTextUpdate = false;
    UpdateTextRenderer(builder);
  }
}
