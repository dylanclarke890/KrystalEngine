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

#include "Krystal.Web/CSS/Masking/Computed/PathOperationWrappers.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "Krystal.Web/CSS/Values/Generic/ValueOrKeywordConversion.hpp"
#include "Krystal.Web/CSS/Values/Specified/Url.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/SVGURIReference.hpp"

namespace krys::web::css
{
  css::computed::GeometryBox ToCSSBoxType(const specified::GeometryBox &box) noexcept
  {
    return krys::SwitchOn(
      box, [](keywords::ContentBox) { return css::computed::GeometryBox::ContentBox; },
      [](keywords::PaddingBox) { return css::computed::GeometryBox::PaddingBox; },
      [](keywords::BorderBox) { return css::computed::GeometryBox::BorderBox; },
      [](keywords::MarginBox) { return css::computed::GeometryBox::MarginBox; },
      [](keywords::FillBox) { return css::computed::GeometryBox::FillBox; },
      [](keywords::StrokeBox) { return css::computed::GeometryBox::StrokeBox; },
      [](keywords::ViewBox) { return css::computed::GeometryBox::ViewBox; });
  }

  Maybe<specified::GeometryBox> ToGeometryBox(css::computed::GeometryBox box) noexcept
  {
    switch (box)
    {
      case css::computed::GeometryBox::BoxMissing: return null;
      case css::computed::GeometryBox::ContentBox: return specified::GeometryBox {keywords::ContentBox {}};
      case css::computed::GeometryBox::PaddingBox: return specified::GeometryBox {keywords::PaddingBox {}};
      case css::computed::GeometryBox::BorderBox:  return specified::GeometryBox {keywords::BorderBox {}};
      case css::computed::GeometryBox::MarginBox:  return specified::GeometryBox {keywords::MarginBox {}};
      case css::computed::GeometryBox::FillBox:    return specified::GeometryBox {keywords::FillBox {}};
      case css::computed::GeometryBox::StrokeBox:  return specified::GeometryBox {keywords::StrokeBox {}};
      case css::computed::GeometryBox::ViewBox:    return specified::GeometryBox {keywords::ViewBox {}};
    }
    krys_unreachable();
  }

  Ref<PathOperation> ReferencePathOperationFor(const ComputationContext &context,
                                               const specified::Url &url) noexcept
  {
    auto styleUrl = ToComputedUrl(url, context.GetDocument());
    auto fragment = SVGURIReference::FragmentIdentifierFromIRIString(styleUrl, context.GetDocument());

    const auto &treeScope = [&]() -> const DocumentOrShadowRoot &
    {
      if (const auto *element = context.GetElement())
      {
        return element->TreeScopeForSVGReferences();
      }
      return context.GetDocument();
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
                                                       computed::PathConversion conversion) noexcept
  {
    if (shape.ReferenceBox() == css::computed::GeometryBox::BoxMissing)
    {
      css::Serialise(builder, shape.GetShape(), conversion);
      return;
    }

    css::Serialise(builder, shape.GetShape(), conversion);
    builder.Append(u8' ');
    css::Serialise(builder, shape.ReferenceBox());
  }
}
