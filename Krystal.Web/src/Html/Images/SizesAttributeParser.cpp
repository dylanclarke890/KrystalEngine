// Copyright 2014 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2025 Apple Inc. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include "Krystal.Web/Html/Images/SizesAttributeParser.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Modules/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/Css/Modules/MediaQueries/MediaQueryParser.hpp"
#include "Krystal.Web/Css/Modules/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/Tokenizer.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/LengthResolution.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SizesCalcParser.hpp"
#include "Krystal.Web/Css/Modules/Values/Units.hpp"
#include "Krystal.Web/Css/Modules/Values/UnitType.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"

namespace krys::web::html
{
  float SizesAttributeParser::ComputeLength(double value, css::LengthUnit unit,
                                            const Document &document) noexcept
  {
    auto *renderer = document.GetRenderView();
    if (!renderer)
    {
      return 0;
    }
    auto &style = renderer->Style();

    css::ToLengthConversionData conversionData(style, &style, renderer->ParentStyle(), renderer);
    // "sizes" is evaluated as it's parsed, before style is resolved, so the font selector may not be
    // consistent yet. The font-relative units measure the view's fonts without it: its style's font is the
    // standard family, which needs no font selector.
    if (unit == css::LengthUnit::Ex || unit == css::LengthUnit::Cap || unit == css::LengthUnit::Ch
        || unit == css::LengthUnit::Ic)
    {
      RefPtr<FontSelector> fontSelector = ShareRefPtr(style.GetFontCascade().GetFontSelector());
      style.GetFontCascade().Update(nullptr);
      auto result = ClampTo<float>(style::ComputeNonCalcLengthDouble(value, unit, conversionData));
      style.GetFontCascade().Update(krys::move(fontSelector));
      return result;
    }
    return ClampTo<float>(style::ComputeNonCalcLengthDouble(value, unit, conversionData));
  }

  SizesAttributeParser::SizesAttributeParser(CSSOMStringView attribute, const Document &document) noexcept
      : _document(CreateWeakPtr(&document))
  {
    css::InputStream inputStream {attribute};
    css::Tokenizer tokenizer(inputStream);
    std::ignore = tokenizer.PumpTokenizer();
    _isValid = Parse(tokenizer.Tokens(), css::ParserContext(document));
  }

  float SizesAttributeParser::Length() const noexcept
  {
    if (_isValid)
    {
      return EffectiveSize();
    }
    return EffectiveSizeDefaultValue();
  }

  Maybe<float> SizesAttributeParser::CalculateLengthInPixels(css::TokenRange range) const noexcept
  {
    const css::Token &startToken = range.Peek();
    css::TokenType type = startToken.Type();
    if (type == css::TokenType::Dimension)
    {
      auto lengthUnit = css::ToUnit<css::LengthUnit>(css::ParseUnitType(startToken.Unit()));
      if (!lengthUnit)
      {
        return null;
      }
      float result = ComputeLength(startToken.NumericValue(), *lengthUnit, *_document);
      if (result >= 0)
      {
        return result;
      }
    }
    else if (type == css::TokenType::Function)
    {
      css::SizesCalcParser calcParser(range, *_document);
      if (!calcParser.IsValid())
      {
        return null;
      }
      return calcParser.Result();
    }
    else if (type == css::TokenType::Number && !startToken.NumericValue())
    {
      return 0.f;
    }

    return null;
  }

  bool SizesAttributeParser::MediaConditionMatches(const css::mq::MediaQuery &mediaCondition) const noexcept
  {
    // A Media Condition cannot have a media type other than screen.
    auto *renderer = _document->GetRenderView();
    if (!renderer)
    {
      return false;
    }
    auto &style = renderer->Style();
    return css::mq::MediaQueryEvaluator {css::mq::ScreenAtom(), *_document, &style}.Evaluate(mediaCondition);
  }

  bool SizesAttributeParser::Parse(css::TokenRange range, const css::ParserContext &context) noexcept
  {
    // 1. If sizes is null, then return 100vw.
    // (An absent attribute is parsed as the empty string, which has no sizes.)
    // 2. Let unparsed sizes list be the result of parsing a comma-separated list of component values from
    //    sizes.
    // 3. If unparsed sizes list is empty, then that is a parse error; return 100vw.
    // 4. Let size be null.
    // 5. For each unparsed size of unparsed sizes list:
    // Split on a comma token and parse the result tokens as (media-condition, length) pairs
    while (!range.IsAtEnd())
    {
      // 5a. Remove all consecutive <whitespace-token>s from the start and end of unparsed size. If unparsed
      //     size is now empty, then that is a parse error; continue.
      auto mediaConditionStart = range;
      // The length is the last component value before the comma which isn't whitespace or a comment
      auto lengthTokenStart = range;
      auto lengthTokenEnd = range;
      while (!range.IsAtEnd() && range.Peek().Type() != css::TokenType::Comma)
      {
        lengthTokenStart = range;
        range.DiscardComponentValue();
        lengthTokenEnd = range;
        range.DiscardWhitespace();
      }
      range.Discard();

      // 5b. If unparsed size consists of a single <ident-token> whose value is an ASCII case-insensitive
      //     match for "auto":
      // 5b.i. If img is null or img does not allow auto-sizes, then that is a parse error; continue.
      // (No image allows auto-sizes, so auto is never a size: it's skipped below.)
      // 5c. If the last component value in unparsed size is a valid non-negative <source-size-value>, then
      //     set size to its value and remove the component value from unparsed size. Any CSS function other
      //     than the math functions is invalid. Otherwise, there is a parse error; continue.
      auto length = CalculateLengthInPixels(lengthTokenStart.RangeUntil(lengthTokenEnd));
      if (!length)
      {
        continue;
      }

      // 5d. Remove all consecutive <whitespace-token>s from the end of unparsed size. If unparsed size is now
      //     empty:
      // 5d.i. If this was not the last item in unparsed sizes list, then that is a parse error.
      // 5d.ii. Return size.
      // (An empty media condition matches.)
      // 5e. Parse the remaining component values in unparsed size as a <media-condition>. If it does not
      //     parse correctly, or it does parse correctly but the <media-condition> evaluates to false, then
      //     continue.
      auto mediaCondition =
        css::mq::MediaQueryParser::ParseCondition(mediaConditionStart.RangeUntil(lengthTokenStart), context);
      if (!mediaCondition)
      {
        continue;
      }
      bool matches = MediaConditionMatches(*mediaCondition);
      css::mq::MediaQueryEvaluator evaluator {css::mq::ScreenAtom()};
      if (evaluator.CollectDynamicDependencies(*mediaCondition)
          != EnumSet<css::mq::MediaQueryDynamicDependency> {})
      {
        _dynamicMediaQueryResults.push_back({css::mq::MediaQueryList {*mediaCondition}, matches});
      }
      if (!matches)
      {
        continue;
      }
      // 5f. Return size.
      _length = *length;
      _lengthWasSet = true;
      return true;
    }

    // 6. Return 100vw.
    // (EffectiveSizeDefaultValue.)
    return false;
  }

  float SizesAttributeParser::EffectiveSize() const noexcept
  {
    if (_lengthWasSet)
    {
      return _length;
    }
    return EffectiveSizeDefaultValue();
  }

  float SizesAttributeParser::EffectiveSizeDefaultValue() const noexcept
  {
    auto *renderer = _document->GetRenderView();
    if (!renderer)
    {
      return 0;
    }
    auto &style = renderer->Style();
    // The default is truncated to whole pixels.
    return static_cast<float>(static_cast<uint32>(ClampTo<float>(
      style::ComputeNonCalcLengthDouble(100.0, css::LengthUnit::Vw, {style, &style, nullptr, renderer}))));
  }
}
