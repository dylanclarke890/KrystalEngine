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

#include "Krystal.Web/Css/Modules/Masking/Computed/PathOperationWrappers.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Url.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Style/Values/CSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueConversion.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordCSSValueCreation.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"
#include "Krystal.Web/Svg/SVGURIReference.hpp"

namespace krys::web::style
{
  // MARK: - Conversion

  CSSBoxType ToCSSBoxType(const css::specified::GeometryBox &box) noexcept
  {
    return krys::SwitchOn(
      box, [](css::keywords::ContentBox) { return CSSBoxType::ContentBox; }, [](css::keywords::PaddingBox)
      { return CSSBoxType::PaddingBox; }, [](css::keywords::BorderBox) { return CSSBoxType::BorderBox; },
      [](css::keywords::MarginBox) { return CSSBoxType::MarginBox; }, [](css::keywords::FillBox)
      { return CSSBoxType::FillBox; }, [](css::keywords::StrokeBox) { return CSSBoxType::StrokeBox; },
      [](css::keywords::ViewBox) { return CSSBoxType::ViewBox; });
  }

  Maybe<css::specified::GeometryBox> ToGeometryBox(CSSBoxType box) noexcept
  {
    switch (box)
    {
      case CSSBoxType::BoxMissing: return null;
      case CSSBoxType::ContentBox: return css::specified::GeometryBox {css::keywords::ContentBox {}};
      case CSSBoxType::PaddingBox: return css::specified::GeometryBox {css::keywords::PaddingBox {}};
      case CSSBoxType::BorderBox:  return css::specified::GeometryBox {css::keywords::BorderBox {}};
      case CSSBoxType::MarginBox:  return css::specified::GeometryBox {css::keywords::MarginBox {}};
      case CSSBoxType::FillBox:    return css::specified::GeometryBox {css::keywords::FillBox {}};
      case CSSBoxType::StrokeBox:  return css::specified::GeometryBox {css::keywords::StrokeBox {}};
      case CSSBoxType::ViewBox:    return css::specified::GeometryBox {css::keywords::ViewBox {}};
    }
    krys_unreachable();
  }

  Ref<PathOperation> ReferencePathOperationFor(BuilderState &state, const css::specified::Url &url) noexcept
  {
    auto styleUrl = ToStyleWithScriptExecutionContext(url, state.GetDocument());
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

  // MARK: - Serialization
  void Serialiser<css::computed::BasicShapePath>::operator()(
    StringBuilder &builder, const css::SerialisationContext &context, const RenderStyle &style,
    const css::computed::BasicShapePath &shape, css::computed::PathConversion conversion) noexcept
  {
    if (shape.ReferenceBox() == CSSBoxType::BoxMissing)
    {
      Serialise(builder, context, style, shape.GetShape(), conversion);
      return;
    }

    Serialise(builder, context, style, shape.GetShape(), conversion);
    builder.Append(u8' ');
    Serialise(builder, context, style, shape.ReferenceBox());
  }
}
