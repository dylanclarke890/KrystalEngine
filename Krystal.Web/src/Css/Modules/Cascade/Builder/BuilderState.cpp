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

#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderStateInlines.hpp"
#include "Krystal.Web/Css/Modules/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Web/Css/Modules/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/Css/Modules/Images/Computed/Gradient.hpp"
#include "Krystal.Web/Css/Modules/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Url.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/RandomCachingKey.hpp"
#include "Krystal.Web/Css/Properties/PropertyQueries.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Loader/Cache/MemoryCache.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/StyleCachedImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleCrossfadeImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleCursorImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleFilterImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleGradientImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleImageSet.hpp"
#include "Krystal.Web/Rendering/Style/StyleInvalidImage.hpp"
#include "Krystal.Web/Svg/Elements/SVGElement.hpp"
#include "Krystal.Web/Svg/Elements/SVGSvgElement.hpp"

#include "Krystal.Web/Css/Modules/Images/Specified/ImageOrNone.hpp"
#include <algorithm>
#include <numeric>

namespace krys::web::style
{
  BuilderState::BuilderState(RenderStyle &style) noexcept : _style(style)
  {
  }

  BuilderState::BuilderState(RenderStyle &style, BuilderContext &&context) noexcept
      : _style(style), _context(krys::move(context)), _cssToLengthConversionData(style, *this)
  {
  }

  BuilderState::~BuilderState() noexcept = default;

  float BuilderState::ZoomWithTextZoomFactor() noexcept
  {
    if (auto *frame = GetDocument().Frame())
    {
      // `-webkit-text-zoom: reset` isn't supported, so the text zoom always applies.
      float textZoomFactor = frame->TextZoomFactor();
      float usedZoom = EvaluationTimeZoomEnabled(*this) ? 1.0f : Style().UsedZoom();
      return usedZoom * textZoomFactor;
    }
    return CssToLengthConversionData().Zoom();
  }

  // SVG handles zooming in a different way compared to CSS. The whole document is scaled instead
  // of each individual length value in the render style / tree. CSSPrimitiveValue::resolveAsLength*()
  // multiplies each resolved length with the zoom multiplier - so for SVG we need to disable that.
  // Though all CSS values that can be applied to outermost <svg> elements (width/height/border/padding...)
  // need to respect the scaling. RenderBox (the parent class of LegacyRenderSVGRoot) grabs values like
  // width/height/border/padding/... from the RenderStyle -> for SVG these values would never scale,
  // if we'd pass a 1.0 zoom factor everywhere. So we only pass a zoom factor of 1.0 for specific
  // properties that are NOT allowed to scale within a zoomed SVG document (letter/word-spacing/font-size).
  bool BuilderState::UseSVGZoomRules() const noexcept
  {
    return Is<SVGElement>(GetElement());
  }

  bool BuilderState::UseSVGZoomRulesForLength() const noexcept
  {
    auto *svgElement = DynamicDowncast<SVGElement>(GetElement());
    return svgElement && !(Is<SVGSvgElement>(*svgElement) && svgElement->ParentNode());
  }

  RefPtr<StyleImage> BuilderState::CreateStyleImage(const css::Value &value) const noexcept
  {
    if (const auto *image = DynamicDowncast<css::TypedValue<css::specified::Image>>(value))
    {
      return CreateStyleImage(image->Get());
    }
    if (const auto *imageOrNone = DynamicDowncast<css::TypedValue<css::specified::ImageOrNone>>(value))
    {
      const auto *image = std::get_if<css::specified::Image>(&imageOrNone->Get().Value);
      return image ? CreateStyleImage(*image) : nullptr;
    }
    return nullptr;
  }

  RefPtr<StyleImage> BuilderState::CreateStyleImage(const css::specified::Image &image) const noexcept
  {
    return krys::SwitchOn(
      image.Value,
      [&](const css::specified::ImageUrl &imageUrl) -> RefPtr<StyleImage>
      {
        if (imageUrl.IsInvalid())
        {
          return StyleInvalidImage::Create();
        }

        // An image the document has already requested starts out loaded, so it isn't requested again.
        auto location = ConvertToStyle(imageUrl.Location, *this);
        CachedResourceHandle<CachedImage> cachedImage;
        auto resourceUrl = MemoryCache::RemoveFragmentIdentifierIfNeeded(location.Resolved);
        if (auto *resource = GetDocument().GetCachedResourceLoader().GetCachedResource(resourceUrl))
        {
          if (auto *loadedImage = DynamicDowncast<CachedImage>(*resource))
          {
            cachedImage = loadedImage;
          }
        }
        return StyleCachedImage::Create(krys::move(location), imageUrl.InitiatorType,
                                        krys::move(cachedImage));
      },
      [&](const css::specified::Gradient &gradient) -> RefPtr<StyleImage>
      { return StyleGradientImage::Create(ConvertToStyle(gradient, *this)); },
      [&](const css::Indirect<css::specified::ImageSetFunction> &imageSet) -> RefPtr<StyleImage>
      {
        const auto &options = (*imageSet)->Options.Value;
        List<ImageWithScale> images;
        images.reserve(options.size());
        for (const auto &option : options)
        {
          Maybe<CSSOMString> type;
          if (option.Type)
          {
            type = option.Type->Parameters;
          }
          images.push_back(ImageWithScale {CreateStyleImage(option.Source),
                                           static_cast<float>(ConvertToStyle(option.Density, *this).Value),
                                           krys::move(type)});
        }

        // The images are kept in authored order for serialisation, with their indices sorted from the lowest
        // resolution to the highest.
        List<size_t> sortedIndices(images.size());
        std::iota(sortedIndices.begin(), sortedIndices.end(), 0uz);
        std::stable_sort(sortedIndices.begin(), sortedIndices.end(), [&images](size_t lhs, size_t rhs)
                         { return images[lhs].ScaleFactor < images[rhs].ScaleFactor; });
        return StyleImageSet::Create(krys::move(images), krys::move(sortedIndices));
      },
      [&](const css::Indirect<css::specified::CrossFadeFunction> &crossFade) -> RefPtr<StyleImage>
      {
        const auto &images = (*crossFade)->Images.Value;
        auto styleImageOf = [&](const css::specified::CrossFadeImage &image) -> RefPtr<StyleImage>
        {
          // FIXME: Colours, as solid colour images.
          const auto *source = std::get_if<css::specified::Image>(&image.Source);
          return source ? CreateStyleImage(*source) : StyleInvalidImage::Create();
        };
        auto weightOf = [&](const css::specified::CrossFadeImage &image) -> Maybe<double>
        {
          if (!image.Weight)
          {
            return null;
          }
          return ConvertToStyle(*image.Weight, *this).Value / 100.0;
        };

        if (images.size() == 1uz)
        {
          // FIXME: A weight below 100% fades the image towards transparent.
          return styleImageOf(images[0uz]);
        }
        if (images.size() != 2uz)
        {
          // FIXME: Blending more than two images.
          return StyleInvalidImage::Create();
        }

        // Missing weights share what the others leave, and the weights are scaled to add up to 100%.
        // FIXME: Weights adding up to less than 100%, which leave the rest transparent.
        auto from = weightOf(images[0uz]);
        auto to = weightOf(images[1uz]);
        if (!from && !to)
        {
          from = to = 0.5;
        }
        else if (!from)
        {
          from = std::max(0.0, 1.0 - *to);
        }
        else if (!to)
        {
          to = std::max(0.0, 1.0 - *from);
        }
        auto total = *from + *to;
        return StyleCrossfadeImage::Create(styleImageOf(images[0uz]), styleImageOf(images[1uz]),
                                           total > 0 ? *to / total : 0.5);
      },
      [&](const css::Indirect<css::specified::FilterImageFunction> &filter) -> RefPtr<StyleImage>
      {
        return StyleFilterImage::Create(CreateStyleImage((*filter)->Source),
                                        ConvertToStyle((*filter)->Effects, *this));
      });
  }

  void BuilderState::RegisterContentAttribute(const CSSOMStringAtom &attributeLocalName) noexcept
  {
    if (Style().GetPseudoElementType() == PseudoElementType::Before
        || Style().GetPseudoElementType() == PseudoElementType::After)
    {
      _registeredContentAttributes.push_back(attributeLocalName);
    }
  }

  void BuilderState::AdjustStyleForInterCharacterRuby() noexcept
  {
    if (!_style.IsInterCharacterRubyPosition() || !GetElement() || !Is<HTMLElement>(*GetElement())
        || GetElement()->TagQualifiedName().TagName() != TagName::rt)
    {
      return;
    }

    _style.SetTextAlign(css::computed::TextAlign::Center);
    if (!_style.GetWritingMode().IsVerticalTypographic())
    {
      std::ignore = _style.SetWritingMode(StyleWritingMode::VerticalLr);
    }
  }

  void BuilderState::UpdateFont() noexcept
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

  void BuilderState::UpdateFontForZoomChange() noexcept
  {
    if (_style.UsedZoom() == ParentStyle().UsedZoom())
    {
      return;
    }

    SetFontDescriptionFontSize(_style.GetFontDescription().SpecifiedSize);
  }

  void BuilderState::UpdateFontForGenericFamilyChange() noexcept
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
      if (css::ValueId sizeIdentifier = childFont.KeywordSizeAsIdentifier();
          sizeIdentifier != css::ValueId::Invalid)
      {
        return style::FontSizeForKeyword(static_cast<uint32>(sizeIdentifier), childFont.UseFixedDefaultSize(),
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
    SetFontSize(newFontDescription, size);
    std::ignore = _style.SetFontDescriptionWithoutUpdate(krys::move(newFontDescription));
  }

  void BuilderState::UpdateFontForOrientationChange() noexcept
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

  void BuilderState::UpdateFontForSizeChange() noexcept
  {
    _style.SynchronizeLetterSpacingWithFontCascadeWithoutUpdate();
    _style.SynchronizeWordSpacingWithFontCascadeWithoutUpdate();
  }

  void BuilderState::SetFontSize(FontCascadeDescription &fontDescription, float size) noexcept
  {
    fontDescription.SpecifiedSize = size;
    auto computedFontSize = style::ComputedFontSizeFromSpecifiedSize(
      size, fontDescription.IsAbsoluteSize, UseSVGZoomRules(), &Style(), GetDocument());
    fontDescription.SetComputedSize(computedFontSize.Size, computedFontSize.UsedZoomFactor);
  }

  css::PropertyId BuilderState::CssPropertyId() const noexcept
  {
    return _currentProperty ? _currentProperty->Id : css::PropertyId::Invalid;
  }

  bool BuilderState::IsCurrentPropertyInvalidAtComputedValueTime() const noexcept
  {
    return _invalidAtComputedValueTimeProperties.test(static_cast<size_t>(CssPropertyId()));
  }

  void BuilderState::SetCurrentPropertyInvalidAtComputedValueTime() noexcept
  {
    _invalidAtComputedValueTimeProperties.set(static_cast<size_t>(CssPropertyId()));
  }

  void BuilderState::SetUsesViewportUnits() noexcept
  {
    _style.SetUsesViewportUnits();
  }

  void BuilderState::SetUsesContainerUnits() noexcept
  {
    _style.SetUsesContainerUnits();
  }

  double
    BuilderState::LookupCSSRandomBaseValue(const css::specified::calc::RandomCachingKey &key,
                                           Maybe<css::keywords::ElementShared> elementShared) const noexcept
  {
    if (!elementShared)
    {
      return GetElement()->LookupCSSRandomBaseValue(_style.GetPseudoElementIdentifier(), key);
    }

    return GetDocument().LookupCSSRandomBaseValue(key);
  }

  // MARK: - Tree Counting Functions

  uint32 BuilderState::SiblingCount() noexcept
  {
    // https://drafts.csswg.org/css-values-5/#funcdef-sibling-count

    krys_debug_assert(GetElement());

    RefPtr parent = ShareRefPtr(GetElement()->ParentElement());
    if (!parent)
    {
      return 1;
    }

    _style.SetUsesTreeCountingFunctions();
    parent->SetChildrenAffectedByBackwardPositionalRules();
    parent->SetChildrenAffectedByForwardPositionalRules();

    uint32 count = 1;
    for (auto sibling = GetElement()->PreviousElementSibling(); sibling;
         sibling = sibling->PreviousElementSibling())
    {
      ++count;
    }
    for (auto sibling = GetElement()->NextElementSibling(); sibling; sibling = sibling->NextElementSibling())
    {
      ++count;
    }
    return count;
  }

  uint32 BuilderState::SiblingIndex() noexcept
  {
    // https://drafts.csswg.org/css-values-5/#funcdef-sibling-index

    krys_debug_assert(GetElement());

    RefPtr parent = ShareRefPtr(GetElement()->ParentElement());
    if (!parent)
    {
      return 1;
    }

    _style.SetUsesTreeCountingFunctions();
    parent->SetChildrenAffectedByBackwardPositionalRules();
    parent->SetChildrenAffectedByForwardPositionalRules();

    uint32 count = 1;
    for (auto sibling = GetElement()->PreviousElementSibling(); sibling;
         sibling = sibling->PreviousElementSibling())
    {
      ++count;
    }
    return count;
  }

  void BuilderState::DisableNativeAppearanceIfNeeded(css::PropertyId propertyID,
                                                     PropertyCascade::Origin origin) noexcept
  {
    auto shouldDisable = [&]
    {
      if (origin != PropertyCascade::Origin::Author)
      {
        return false;
      }
      if (!css::DisablesNativeAppearance(propertyID))
      {
        return false;
      }
      // FIXME: `Element::isDevolvableWidget()` comes with the form controls; the devolvable widgets are the
      // elements the user agent style gives an appearance.
      return RenderTheme::HasAppearanceForElementTypeFromUAStyle(*GetElement());
    };

    if (shouldDisable())
    {
      _style.SetNativeAppearanceDisabled(true);
    }
  }
}
