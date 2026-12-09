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

#pragma once

#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/Modifiers/NumericRange.hpp"

namespace krys::web
{
  class Element;
  class FontCascade;
  class RenderStyle;
  class RenderView;
}

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css
{
  class ToLengthConversionData
  {
  private:
    const RenderStyle *_style {nullptr};
    const RenderStyle *_rootStyle {nullptr};
    const RenderStyle *_parentStyle {nullptr};
    const web::RenderView *_renderView {nullptr};
    RefPtr<const Element> _elementForContainerUnitResolution;
    Maybe<float> _zoom;
    Maybe<PropertyId> _propertyToCompute;
    CheckedPtr<css::StyleBuilderState> _styleBuilderState;
    NumericRangeZoomOptions _rangeZoomOption {NumericRangeZoomOptions::Default};
    /// @brief Whether the style being built is the root element's own.
    bool _isRootElement {false};

  public:
    ToLengthConversionData() noexcept;

    ToLengthConversionData(const ToLengthConversionData &) noexcept;

    ToLengthConversionData(ToLengthConversionData &&) noexcept;

    ToLengthConversionData &operator=(const ToLengthConversionData &) noexcept;

    ToLengthConversionData &operator=(ToLengthConversionData &&) noexcept;

    /// @brief This is used during style building. The 'zoom' property is taken into account.
    ToLengthConversionData(const RenderStyle &, css::StyleBuilderState &) noexcept;

    /// @brief This constructor ignores the `zoom` property.
    ToLengthConversionData(const RenderStyle &, const RenderStyle *rootStyle, const RenderStyle *parentStyle,
                           const web::RenderView *,
                           const Element *elementForContainerUnitResolution = nullptr) noexcept;

    ~ToLengthConversionData() noexcept;

    /// @brief The context of a value outside any element, such as an at-rule's descriptor: font-relative
    /// units resolve against the initial font, and without a viewport, viewport units are zero.
    /// @see https://drafts.csswg.org/css-values-4/#font-relative-lengths
    KRYS_NODISCARD static const ToLengthConversionData &WithoutElement() noexcept;

    KRYS_NODISCARD const RenderStyle *Style() const noexcept
    {
      return _style;
    }

    KRYS_NODISCARD const RenderStyle *RootStyle() const noexcept
    {
      return _rootStyle;
    }

    KRYS_NODISCARD const RenderStyle *ParentStyle() const noexcept
    {
      return _parentStyle;
    }

    KRYS_NODISCARD float Zoom() const noexcept;

    KRYS_NODISCARD NumericRangeZoomOptions RangeZoomOption() const noexcept
    {
      return _rangeZoomOption;
    }

    KRYS_NODISCARD bool ComputingFontSize() const noexcept
    {
      return _propertyToCompute == PropertyId::FontSize;
    }

    KRYS_NODISCARD bool ComputingLineHeight() const noexcept
    {
      return _propertyToCompute == PropertyId::LineHeight;
    }

    KRYS_NODISCARD PropertyId PropertyToCompute() const noexcept
    {
      return _propertyToCompute.value_or(PropertyId::Invalid);
    }

    KRYS_NODISCARD bool EvaluationTimeZoomEnabled() const noexcept;

    KRYS_NODISCARD const web::RenderView *GetRenderView() const noexcept
    {
      return _renderView;
    }

    KRYS_NODISCARD const Element *ElementForContainerUnitResolution() const noexcept
    {
      return _elementForContainerUnitResolution.get();
    }

    KRYS_NODISCARD const FontCascade &FontCascadeForFontUnits() const noexcept;

    KRYS_NODISCARD float ComputedLineHeightForFontUnits() const noexcept;

    /// @brief The style whose font the root font-relative units, such as `rem`, use; null without a root.
    /// The root element's own properties use its own font, but for `font-size`, which uses the initial one.
    /// @see https://drafts.csswg.org/css-values-4/#font-relative-lengths
    KRYS_NODISCARD const RenderStyle *RootStyleForFontUnits() const noexcept;

    /// @brief The style whose line height `rlh` uses. As `RootStyleForFontUnits()`, but the root element's
    /// `line-height` uses the initial one too.
    KRYS_NODISCARD const RenderStyle *RootStyleForLineHeightUnits() const noexcept;

    KRYS_NODISCARD SizeF DefaultViewportFactor() const noexcept;

    KRYS_NODISCARD SizeF SmallViewportFactor() const noexcept;

    KRYS_NODISCARD SizeF LargeViewportFactor() const noexcept;

    KRYS_NODISCARD SizeF DynamicViewportFactor() const noexcept;

    KRYS_NODISCARD ToLengthConversionData CopyForFontSize() const noexcept
    {
      ToLengthConversionData copy(*this);
      copy._zoom = 1.f;
      copy._propertyToCompute = PropertyId::FontSize;
      return copy;
    }

    KRYS_NODISCARD ToLengthConversionData CopyWithAdjustedZoom(
      float zoom, NumericRangeZoomOptions rangeZoomOption = NumericRangeZoomOptions::Default) const noexcept
    {
      ToLengthConversionData copy(*this);
      copy._zoom = zoom;
      copy._rangeZoomOption = rangeZoomOption;
      return copy;
    }

    KRYS_NODISCARD ToLengthConversionData CopyForLineHeight(float zoom) const noexcept
    {
      ToLengthConversionData copy(*this);
      copy._zoom = zoom;
      copy._propertyToCompute = PropertyId::LineHeight;
      copy._rangeZoomOption = NumericRangeZoomOptions::Unzoomed;
      return copy;
    }

    void SetUsesContainerUnits() const noexcept;

    KRYS_NODISCARD css::StyleBuilderState *StyleBuilderState() const noexcept;
  };
}
