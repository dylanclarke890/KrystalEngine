/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005-2022 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007, 2008 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (c) 2011, Code Aurora Forum. All rights reserved.
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2012, 2013 Google Inc. All rights reserved.
 * Copyright (C) 2014 Igalia S.L.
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

#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderStateInlines.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/Page/Settings.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"

#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"

namespace krys::web::css
{
  StyleBuilderState::StyleBuilderState(ComputedStyle &style) noexcept : _style(style)
  {
  }

  StyleBuilderState::StyleBuilderState(ComputedStyle &style, StyleBuilderContext &&context) noexcept
      : _style(style), _context(krys::move(context)), _cssToLengthConversionData(style, *this)
  {
  }

  StyleBuilderState::~StyleBuilderState() noexcept = default;

  float StyleBuilderState::TextZoomFactor() const noexcept
  {
    // `-webkit-text-zoom: reset` isn't supported, so the text zoom always applies.
    auto *frame = GetDocument().Frame();
    return frame ? frame->TextZoomFactor() : 1.0f;
  }

  // SVG handles zooming in a different way compared to CSS. The whole document is scaled instead
  // of each individual length value in the render style / tree. Converting a length
  // multiplies it with the zoom multiplier - so for SVG we need to disable that.
  // Though all CSS values that can be applied to outermost <svg> elements (width/height/border/padding...)
  // need to respect the scaling. RenderBox (the parent class of LegacyRenderSVGRoot) grabs values like
  // width/height/border/padding/... from the ComputedStyle -> for SVG these values would never scale,
  // if we'd pass a 1.0 zoom factor everywhere. So we only pass a zoom factor of 1.0 for specific
  // properties that are NOT allowed to scale within a zoomed SVG document (letter/word-spacing/font-size).
  bool StyleBuilderState::UseSVGZoomRules() const noexcept
  {
    return Is<SVGElement>(GetElement());
  }

  bool StyleBuilderState::UseSVGZoomRulesForLength() const noexcept
  {
    auto *svgElement = DynamicDowncast<SVGElement>(GetElement());
    return svgElement && !(Is<SVGSvgElement>(*svgElement) && svgElement->ParentNode());
  }

  void StyleBuilderState::RegisterContentAttribute(const CSSOMStringAtom &attributeLocalName) noexcept
  {
    if (Style().GetPseudoElementType() == css::PseudoElementType::Before
        || Style().GetPseudoElementType() == css::PseudoElementType::After)
    {
      _registeredContentAttributes.push_back(attributeLocalName);
    }
  }

  void StyleBuilderState::AdjustStyleForInterCharacterRuby() noexcept
  {
    if (_style.RubyPosition() != css::computed::RubyPosition::InterCharacter || !GetElement()
        || !Is<HTMLElement>(*GetElement()) || GetElement()->TagQualifiedName().TagName() != TagName::rt)
    {
      return;
    }

    _style.SetTextAlign(computed::TextAlign::Center);
    if (!_style.GetWritingMode().IsVerticalTypographic())
    {
      std::ignore = _style.SetWritingMode(StyleWritingMode::VerticalLr);
    }
  }

  void StyleBuilderState::UpdateFont() noexcept
  {
    auto &fontSelector = GetDocument().GetFontSelector();

    auto needsUpdate = [&]
    {
      return _fontDirty || !_style.GetFontCascade().Fonts();
    };

    if (!needsUpdate())
    {
      return;
    }

    UpdateFontForGenericFamilyChange();
    UpdateFontForZoomChange();
    UpdateFontForOrientationChange();
    UpdateFontForSizeChange();

    _style.GetFontCascade().Update(ShareRefPtr<FontSelector>(&fontSelector));
    // `font-size-adjust: from-font` computes to the primary font's aspect value, which descendants inherit.
    if (_style.GetFontDescription().SizeAdjust.ShouldResolveFromFont())
    {
      (void)_style.GetFontCascade().PrimaryFont();
    }

    _fontDirty = false;
  }

  void StyleBuilderState::UpdateFontForZoomChange() noexcept
  {
    if (_style.UsedZoom() == ParentStyle().UsedZoom())
    {
      return;
    }

    SetFontDescriptionFontSize(_style.SpecifiedFontSize());
  }

  void StyleBuilderState::UpdateFontForGenericFamilyChange() noexcept
  {
    const auto &childFont = _style.GetFontDescription();

    if (childFont.IsAbsoluteSize)
    {
      return;
    }

    const auto &parentFont = ParentStyle().GetFontDescription();
    if (childFont.UseFixedDefaultSize() == parentFont.UseFixedDefaultSize())
    {
      return;
    }

    // We know the parent is monospace or the child is monospace, and that font
    // size was unspecified. We want to scale our font size as appropriate.
    // If the font uses a keyword size, then we refetch from the table rather than
    // multiplying by our scale factor.
    float size = [&]
    {
      if (KeywordId sizeIdentifier = childFont.KeywordSizeAsIdentifier();
          sizeIdentifier != KeywordId::Invalid)
      {
        return css::FontSizeForKeyword(static_cast<uint32>(sizeIdentifier), childFont.UseFixedDefaultSize(),
                                       GetDocument());
      }

      const auto &settings = GetDocument().GetSettings().Values;
      auto fixedSize = settings.DefaultFixedFontSize;
      auto defaultSize = settings.DefaultFontSize;
      float fixedScaleFactor =
        (fixedSize && defaultSize) ? static_cast<float>(fixedSize) / static_cast<float>(defaultSize) : 1;
      return parentFont.UseFixedDefaultSize() ? childFont.SpecifiedSize / fixedScaleFactor
                                              : childFont.SpecifiedSize * fixedScaleFactor;
    }();

    auto newFontDescription = childFont;
    SetFontSize(newFontDescription, computed::FontSize {size});
    std::ignore = _style.SetFontDescriptionWithoutUpdate(krys::move(newFontDescription));
  }

  void StyleBuilderState::UpdateFontForOrientationChange() noexcept
  {
    auto [fontOrientation, glyphOrientation] = _style.FontAndGlyphOrientation();

    const auto &fontDescription = _style.GetFontDescription();
    if (fontDescription.Orientation == fontOrientation
        && fontDescription.NonCJKOrientation == glyphOrientation)
    {
      return;
    }

    auto newFontDescription = fontDescription;
    newFontDescription.NonCJKOrientation = glyphOrientation;
    newFontDescription.Orientation = fontOrientation;
    std::ignore = _style.SetFontDescriptionWithoutUpdate(krys::move(newFontDescription));
  }

  void StyleBuilderState::UpdateFontForSizeChange() noexcept
  {
    _style.SynchronizeLetterSpacingWithFontCascadeWithoutUpdate();
    _style.SynchronizeWordSpacingWithFontCascadeWithoutUpdate();
  }

  void StyleBuilderState::SetFontSize(FontCascadeDescription &fontDescription,
                                      computed::FontSize value) noexcept
  {
    float size = value.Value.UnresolvedValue();
    fontDescription.SpecifiedSize = size;
    auto computedFontSize = css::ComputedFontSizeFromSpecifiedSize(
      size, fontDescription.IsAbsoluteSize, UseSVGZoomRules(), &Style(), GetDocument());
    fontDescription.SetComputedSize(computedFontSize.Size, computedFontSize.UsedZoomFactor);
  }

  PropertyId StyleBuilderState::CssPropertyId() const noexcept
  {
    return _currentProperty ? _currentProperty->Id : PropertyId::Invalid;
  }

  bool StyleBuilderState::IsCurrentPropertyInvalidAtComputedValueTime() const noexcept
  {
    return _invalidAtComputedValueTimeProperties.test(static_cast<size_t>(CssPropertyId()));
  }

  void StyleBuilderState::SetCurrentPropertyInvalidAtComputedValueTime() noexcept
  {
    _invalidAtComputedValueTimeProperties.set(static_cast<size_t>(CssPropertyId()));
  }

  void StyleBuilderState::SetUsesViewportUnits() noexcept
  {
    _style.SetUsesViewportUnits();
  }

  void StyleBuilderState::SetUsesContainerUnits() noexcept
  {
    _style.SetUsesContainerUnits();
  }
}
