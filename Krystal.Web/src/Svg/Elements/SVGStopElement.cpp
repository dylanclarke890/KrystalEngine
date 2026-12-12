/*
 * Copyright (C) 2004, 2005, 2007, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2018-2019 Apple Inc. All rights reserved.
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
 */

#include "Krystal.Web/Svg/Elements/SVGStopElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/SVG/RenderSVGGradientStop.hpp"
#include "Krystal.Web/Svg/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/Svg/SVGNames.hpp"
#include <charconv>

namespace krys::web
{
  namespace
  {
    // The number the string is, after any leading whitespace, or 0 if it isn't one.
    KRYS_NODISCARD float ToFloat(DOMStringView string) noexcept
    {
      while (!string.empty() && text::IsASCIIWhitespace(string.front()))
      {
        string.remove_prefix(1);
      }
      if (!string.empty() && string.front() == u8'+')
      {
        string.remove_prefix(1);
      }

      float value = 0;
      auto first = reinterpret_cast<const char *>(string.data());
      auto last = first + string.size();
      auto result = std::from_chars(first, last, value);
      return result.ec == std::errc {} && result.ptr == last ? value : 0;
    }
  }

  SVGStopElement::SVGStopElement(Document &document) noexcept
      : SVGElement(document, CreateUnique<PropertyRegistry>(*this), SVGElementInterface::Stop),
        _offset(SVGAnimatedNumber::Create(this, 0))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGStopElement::_offset>(SVGNames::OffsetAttr());
    }
  }

  void SVGStopElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                        Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::OffsetAttr())
    {
      auto string = value.value_or(DOMStringView {});
      if (string.ends_with(u8'%'))
      {
        _offset->SetBaseValInternal(ToFloat(string.substr(0, string.size() - 1)) / 100.0f);
      }
      else
      {
        _offset->SetBaseValInternal(ToFloat(string));
      }
    }

    SVGElement::AttributeChanged(name, oldValue, value);
  }

  void SVGStopElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    if (PropertyRegistry::IsKnownAttribute(attributeName))
    {
      krys_debug_assert(attributeName == SVGNames::OffsetAttr());
      InstanceInvalidationGuard guard(*this);
      UpdateSVGRendererForElementChange();
      return;
    }

    SVGElement::SVGAttributeChanged(attributeName);
  }

  RenderPtr<RenderElement> SVGStopElement::CreateElementRenderer(css::ComputedStyle &&style) noexcept
  {
    return CreateRenderer<RenderSVGGradientStop>(*this, krys::move(style));
  }

  bool SVGStopElement::RendererIsNeeded(const css::ComputedStyle &) noexcept
  {
    return true;
  }

  Colour SVGStopElement::StopColorIncludingOpacity() const noexcept
  {
    // Return initial value 'black' as per web specification below:
    // https://svgwg.org/svg2-draft/pservers.html#StopColorProperties
    if (!Renderer())
    {
      return Colour::black;
    }

    auto &style = Renderer()->Style();
    auto stopColor = style.ColorResolvingCurrentColor(style.StopColor());
    return stopColor.ColourWithAlphaMultipliedBy(style.StopOpacity().Value.Value);
  }
}
