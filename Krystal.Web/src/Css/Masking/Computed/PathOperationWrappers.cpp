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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Masking/Computed/PathOperationWrappers.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/Css/Values/Specified/Url.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"
#include "Krystal.Web/Svg/SVGURIReference.hpp"

namespace krys::web::css
{
  CSSBoxType ToCSSBoxType(const specified::GeometryBox &box) noexcept
  {
    return krys::SwitchOn(
      box, [](keywords::ContentBox) { return CSSBoxType::ContentBox; }, [](keywords::PaddingBox)
      { return CSSBoxType::PaddingBox; }, [](keywords::BorderBox) { return CSSBoxType::BorderBox; },
      [](keywords::MarginBox) { return CSSBoxType::MarginBox; }, [](keywords::FillBox)
      { return CSSBoxType::FillBox; }, [](keywords::StrokeBox) { return CSSBoxType::StrokeBox; },
      [](keywords::ViewBox) { return CSSBoxType::ViewBox; });
  }

  Maybe<specified::GeometryBox> ToGeometryBox(CSSBoxType box) noexcept
  {
    switch (box)
    {
      case CSSBoxType::BoxMissing: return null;
      case CSSBoxType::ContentBox: return specified::GeometryBox {keywords::ContentBox {}};
      case CSSBoxType::PaddingBox: return specified::GeometryBox {keywords::PaddingBox {}};
      case CSSBoxType::BorderBox:  return specified::GeometryBox {keywords::BorderBox {}};
      case CSSBoxType::MarginBox:  return specified::GeometryBox {keywords::MarginBox {}};
      case CSSBoxType::FillBox:    return specified::GeometryBox {keywords::FillBox {}};
      case CSSBoxType::StrokeBox:  return specified::GeometryBox {keywords::StrokeBox {}};
      case CSSBoxType::ViewBox:    return specified::GeometryBox {keywords::ViewBox {}};
    }
    krys_unreachable();
  }

  Ref<PathOperation> ReferencePathOperationFor(const StyleBuilderState &state,
                                               const specified::Url &url) noexcept
  {
    auto styleUrl = ToComputedUrl(url, state.GetDocument());
    auto fragment = SVGURIReference::FragmentIdentifierFromIRIString(styleUrl, state.GetDocument());

    const auto &treeScope = [&]() -> const DocumentOrShadowRoot &
    {
      if (const auto *element = state.GetElement())
      {
        return element->TreeScopeForSVGReferences();
      }
      return state.GetDocument();
    }();
    auto target = SVGURIReference::TargetElementFromIRIString(styleUrl, treeScope);

    return ReferencePathOperation::Create(styleUrl, fragment,
                                          DynamicDowncast<SVGElement>(target.Element.get()));
  }
}

namespace krys::web::css::traits
{
  void Serialise<computed::BasicShapePath>::operator()(StringBuilder &builder,
                                                       const computed::BasicShapePath &shape,
                                                       const RenderStyle &style,
                                                       computed::PathConversion conversion) noexcept
  {
    if (shape.ReferenceBox() == CSSBoxType::BoxMissing)
    {
      css::Serialise(builder, shape.GetShape(), style, conversion);
      return;
    }

    css::Serialise(builder, shape.GetShape(), style, conversion);
    builder.Append(u8' ');
    css::Serialise(builder, shape.ReferenceBox(), style);
  }
}
