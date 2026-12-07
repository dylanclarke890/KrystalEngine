/*
 * Copyright (C) 2013 Google Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Values/Internals/ToLengthConversionData.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Dom/Nodes/Element.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeFonts.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCache.hpp"
#include "Krystal.Web/Rendering/RenderView.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"

namespace krys::web::css
{
  ToLengthConversionData::ToLengthConversionData() noexcept = default;

  ToLengthConversionData::ToLengthConversionData(const ToLengthConversionData &) noexcept = default;

  ToLengthConversionData::ToLengthConversionData(ToLengthConversionData &&) noexcept = default;

  ToLengthConversionData &
    ToLengthConversionData::operator=(const ToLengthConversionData &) noexcept = default;

  ToLengthConversionData &ToLengthConversionData::operator=(ToLengthConversionData &&) noexcept = default;

  ToLengthConversionData::ToLengthConversionData(const RenderStyle &style,
                                                 style::BuilderState &builderState) noexcept
      : _style(&style), _rootStyle(builderState.RootElementStyle()),
        _parentStyle(&builderState.ParentStyle()), _renderView(builderState.GetDocument().GetRenderView()),
        _elementForContainerUnitResolution(ShareRefPtr(builderState.GetElement())),
        _styleBuilderState(ShareCheckedPtr(&builderState)),
        _isRootElement(builderState.GetElement() && !style.GetPseudoElementType()
                       && builderState.GetElement() == builderState.GetDocument().DocumentElement().get())
  {
  }

  ToLengthConversionData::ToLengthConversionData(const RenderStyle &style, const RenderStyle *rootStyle,
                                                 const RenderStyle *parentStyle,
                                                 const web::RenderView *renderView,
                                                 const Element *elementForContainerUnitResolution) noexcept
      : _style(&style), _rootStyle(rootStyle), _parentStyle(parentStyle), _renderView(renderView),
        _elementForContainerUnitResolution(ShareRefPtr(elementForContainerUnitResolution)), _zoom(1.f)
  {
  }

  ToLengthConversionData::~ToLengthConversionData() noexcept = default;

  namespace
  {
    /// @brief The initial style with the initial font resolved: the standard family at `medium`, 16px.
    KRYS_NODISCARD RenderStyle CreateInitialStyleWithFont() noexcept
    {
      auto style = RenderStyle::Create();
      FontCascadeDescription description;
      description.Families[0] = generic_font_family_names::StandardFamily();
      description.SetKeywordSizeFromIdentifier(ValueId::Medium);
      description.SpecifiedSize = 16.0f;
      description.SetComputedSize(16.0f);
      FontCascade fontCascade {krys::move(description), style.GetFontCascade()};
      fontCascade.Update();
      style.SetFontCascade(krys::move(fontCascade));
      return style;
    }
  }

  const ToLengthConversionData &ToLengthConversionData::WithoutElement() noexcept
  {
    static MainThreadNeverDestroyed<RenderStyle> initialStyle {CreateInitialStyleWithFont()};
    static MainThreadNeverDestroyed<ToLengthConversionData> conversionData {
      *initialStyle.get(), initialStyle.get(), nullptr, nullptr};
    // Like a document's, the initial font's fonts are made again when the font cache changes.
    const auto &fontCascade = initialStyle.get()->GetFontCascade();
    if (auto *fonts = fontCascade.Fonts();
        !fonts || fonts->Generation() != FontCache::Singleton().Generation())
    {
      fontCascade.Update();
    }
    return conversionData;
  }

  const FontCascade &ToLengthConversionData::FontCascadeForFontUnits() const noexcept
  {
    if (ComputingFontSize())
    {
      krys_debug_assert(ParentStyle());
      return ParentStyle()->GetFontCascade();
    }
    krys_debug_assert(Style());
    return Style()->GetFontCascade();
  }

  float ToLengthConversionData::ComputedLineHeightForFontUnits() const noexcept
  {
    if (ComputingFontSize())
    {
      krys_debug_assert(ParentStyle());
      return ParentStyle()->ComputedLineHeight();
    }
    krys_debug_assert(Style());
    return Style()->ComputedLineHeight();
  }

  const RenderStyle *ToLengthConversionData::RootStyleForFontUnits() const noexcept
  {
    if (!_isRootElement)
    {
      return _rootStyle;
    }
    return ComputingFontSize() ? _parentStyle : _style;
  }

  const RenderStyle *ToLengthConversionData::RootStyleForLineHeightUnits() const noexcept
  {
    return _isRootElement && ComputingLineHeight() ? _parentStyle : RootStyleForFontUnits();
  }

  float ToLengthConversionData::Zoom() const noexcept
  {
    return _zoom.value_or(_style ? _style->UsedZoom() : 1.f);
  }

  SizeF ToLengthConversionData::DefaultViewportFactor() const noexcept
  {
    if (_styleBuilderState)
    {
      _styleBuilderState->SetUsesViewportUnits();
    }

    if (!_renderView)
    {
      return {};
    }

    return _renderView->SizeForCSSDefaultViewportUnits(_rootStyle) / 100.0f;
  }

  SizeF ToLengthConversionData::SmallViewportFactor() const noexcept
  {
    if (_styleBuilderState)
    {
      _styleBuilderState->SetUsesViewportUnits();
    }

    if (!_renderView)
    {
      return {};
    }

    return _renderView->SizeForCSSSmallViewportUnits(_rootStyle) / 100.0f;
  }

  SizeF ToLengthConversionData::LargeViewportFactor() const noexcept
  {
    if (_styleBuilderState)
    {
      _styleBuilderState->SetUsesViewportUnits();
    }

    if (!_renderView)
    {
      return {};
    }

    return _renderView->SizeForCSSLargeViewportUnits(_rootStyle) / 100.0f;
  }

  SizeF ToLengthConversionData::DynamicViewportFactor() const noexcept
  {
    if (_styleBuilderState)
    {
      _styleBuilderState->SetUsesViewportUnits();
    }

    if (!_renderView)
    {
      return {};
    }

    return _renderView->SizeForCSSDynamicViewportUnits(_rootStyle) / 100.0f;
  }

  void ToLengthConversionData::SetUsesContainerUnits() const noexcept
  {
    if (_styleBuilderState)
    {
      _styleBuilderState->SetUsesContainerUnits();
    }
  }

  style::BuilderState *ToLengthConversionData::StyleBuilderState() const noexcept
  {
    return _styleBuilderState.get();
  }

  bool ToLengthConversionData::EvaluationTimeZoomEnabled() const noexcept
  {
    krys_debug_assert(_style);
    return _style->EvaluationTimeZoomEnabled();
  }
}
