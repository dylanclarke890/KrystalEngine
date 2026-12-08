/*
 * Copyright (C) 2000 Lars Knoll (knoll@kde.org)
 *           (C) 2000 Antti Koivisto (koivisto@kde.org)
 *           (C) 2000 Dirk Mueller (mueller@kde.org)
 * Copyright (C) 2003-2023 Apple Inc. All rights reserved.
 * Copyright (C) 2014-2021 Google Inc. All rights reserved.
 * Copyright (C) 2006 Graham Dennis (graham.dennis@gmail.com)
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle.hpp"

namespace krys::web
{
  class RenderStyleBase
  {
  public:
    ~RenderStyleBase() noexcept = default;

    KRYS_NODISCARD inline bool UsesViewportUnits() const noexcept;

    inline void SetUsesViewportUnits() noexcept;

    KRYS_NODISCARD inline bool UsesContainerUnits() const noexcept;

    inline void SetUsesContainerUnits() noexcept;

    KRYS_NODISCARD inline bool UseTreeCountingFunctions() const noexcept;

    inline void SetUsesTreeCountingFunctions() noexcept;

    KRYS_NODISCARD inline bool IsLink() const noexcept;

    inline void SetIsLink(bool) noexcept;

    KRYS_NODISCARD inline bool EmptyState() const noexcept;

    inline void SetEmptyState(bool) noexcept;

    KRYS_NODISCARD inline bool FirstChildState() const noexcept;

    inline void SetFirstChildState() noexcept;

    KRYS_NODISCARD inline bool LastChildState() const noexcept;

    inline void SetLastChildState() noexcept;

    KRYS_NODISCARD inline bool HasExplicitlyInheritedProperties() const noexcept;

    inline void SetHasExplicitlyInheritedProperties() noexcept;

    KRYS_NODISCARD inline bool DisallowsFastPathInheritance() const noexcept;

    inline void SetDisallowsFastPathInheritance() noexcept;

    KRYS_NODISCARD inline bool HasDisplayAffectedByAnimations() const noexcept;

    inline void SetHasDisplayAffectedByAnimations() noexcept;

    KRYS_NODISCARD inline bool TransformStyleForcedToFlat() const noexcept;

    inline void SetTransformStyleForcedToFlat(bool) noexcept;

    inline void SetUsesAnchorFunctions() noexcept;

    KRYS_NODISCARD inline bool UsesAnchorFunctions() const noexcept;

    inline void SetAnchorFunctionScrollCompensatedAxes(EnumSet<BoxAxis>) noexcept;

    KRYS_NODISCARD inline EnumSet<BoxAxis> AnchorFunctionScrollCompensatedAxes() const noexcept;

    inline void SetIsPopoverInvoker() noexcept;

    KRYS_NODISCARD inline bool IsPopoverInvoker() const noexcept;

    KRYS_NODISCARD inline bool NativeAppearanceDisabled() const noexcept;

    inline void SetNativeAppearanceDisabled(bool) noexcept;

    KRYS_NODISCARD inline web::LineBoxSizing LineBoxSizing() const noexcept;

    inline void SetLineBoxSizing(web::LineBoxSizing) noexcept;

    KRYS_NODISCARD inline bool InsideSubmitButton() const noexcept;

    inline void SetInsideSubmitButton(bool) noexcept;

    KRYS_NODISCARD inline EnumSet<EventListenerRegionType> EventListenerRegionTypes() const noexcept;

    inline void SetEventListenerRegionTypes(EnumSet<EventListenerRegionType>) noexcept;

    // No setter. Set via `RenderStyleProperties::setBlendMode()`.
    KRYS_NODISCARD inline bool IsInSubtreeWithBlendMode() const noexcept;

    KRYS_NODISCARD inline bool IsForceHidden() const noexcept;

    inline void SetIsForceHidden() noexcept;

    KRYS_NODISCARD inline bool AutoRevealsWhenFound() const noexcept;

    inline void SetAutoRevealsWhenFound() noexcept;

    KRYS_NODISCARD inline bool HasAttrContent() const noexcept;

    inline void SetHasAttrContent() noexcept;

    KRYS_NODISCARD inline Maybe<size_t> UsedPositionOptionIndex() const noexcept;

    inline void SetUsedPositionOptionIndex(Maybe<size_t>) noexcept;

    KRYS_NODISCARD inline bool EffectiveInert() const noexcept;

    inline void SetEffectiveInert(bool) noexcept;

    KRYS_NODISCARD inline bool
      IsEffectivelyTransparent() const noexcept; // This or any ancestor has opacity 0.

    inline void SetIsEffectivelyTransparent(bool) noexcept;

    // No setter. Set via `RenderStyleProperties::setDisplay()`.
    KRYS_NODISCARD constexpr inline css::computed::Display OriginalDisplay() const noexcept;

    // `effectiveDisplay()` getter is an alias of `RenderStyleProperties::display()`.
    KRYS_NODISCARD inline css::computed::Display EffectiveDisplay() const noexcept;

    inline void SetEffectiveDisplay(css::computed::Display) noexcept;

    KRYS_NODISCARD inline css::computed::Appearance UsedAppearance() const noexcept;

    inline void SetUsedAppearance(css::computed::Appearance) noexcept;

    // usedContentVisibility will return ContentVisibility::Hidden in a content-visibility: hidden subtree
    // (overriding content-visibility: auto at all times), ContentVisibility::Auto in a content-visibility:
    // auto subtree (when the content is not user relevant and thus skipped), and ContentVisibility::Visible
    // otherwise.
    KRYS_NODISCARD inline css::computed::ContentVisibility UsedContentVisibility() const noexcept;

    inline void SetUsedContentVisibility(css::computed::ContentVisibility) noexcept;

    // 'touch-action' behavior depends on values in ancestors. We use an additional inherited property to
    // implement that.
    KRYS_NODISCARD inline css::computed::TouchAction UsedTouchAction() const noexcept;

    inline void SetUsedTouchAction(css::computed::TouchAction) noexcept;

    KRYS_NODISCARD inline css::computed::ZIndex UsedZIndex() const noexcept;

    inline void SetUsedZIndex(css::computed::ZIndex) noexcept;

    // MARK: - Pseudo element/style

    KRYS_NODISCARD inline Maybe<PseudoElementType> GetPseudoElementType() const noexcept;

    KRYS_NODISCARD inline const CSSOMStringAtom &PseudoElementNameArgument() const noexcept;

    KRYS_NODISCARD inline Maybe<style::PseudoElementIdentifier> GetPseudoElementIdentifier() const noexcept;

    inline void SetPseudoElementIdentifier(Maybe<style::PseudoElementIdentifier> &&) noexcept;

    KRYS_NODISCARD inline bool HasAnyPublicPseudoStyles() const noexcept;

    KRYS_NODISCARD inline bool HasPseudoStyle(PseudoElementType) const noexcept;

    inline void SetHasPseudoStyles(EnumSet<PseudoElementType>) noexcept;

    KRYS_NODISCARD RenderStyle *GetCachedPseudoStyle(const style::PseudoElementIdentifier &) const noexcept;

    RenderStyle *AddCachedPseudoStyle(UniquePtr<RenderStyle>) noexcept;

    KRYS_NODISCARD bool HasCachedPseudoStyles() const noexcept
    {
      return _computedStyle._cachedPseudoStyles && !_computedStyle._cachedPseudoStyles->Styles.empty();
    }

    const style::PseudoStyleCache *CachedPseudoStyles() const
    {
      return _computedStyle._cachedPseudoStyles.get();
    }

    // MARK: - Custom properties

    KRYS_NODISCARD inline const style::CustomPropertyData &InheritedCustomProperties() const noexcept;

    KRYS_NODISCARD inline const style::CustomPropertyData &NonInheritedCustomProperties() const noexcept;

    KRYS_NODISCARD const css::computed::CustomProperty *
      CustomPropertyValue(const CSSOMStringAtom &) const noexcept;

    void SetCustomPropertyValue(Ref<const css::computed::CustomProperty> &&, bool isInherited) noexcept;

    KRYS_NODISCARD bool CustomPropertyValueEqual(const RenderStyleBase &,
                                                 const CSSOMStringAtom &) const noexcept;

    KRYS_NODISCARD bool CustomPropertiesEqual(const RenderStyleBase &) const noexcept;

    void DeduplicateCustomProperties(const RenderStyleBase &) noexcept;

    // MARK: - Custom paint

    void AddCustomPaintWatchProperty(const CSSOMStringAtom &) noexcept;

    // MARK: - Zoom

    KRYS_NODISCARD inline bool EvaluationTimeZoomEnabled() const noexcept;

    inline void SetEvaluationTimeZoomEnabled(bool) noexcept;

    KRYS_NODISCARD inline float DeviceScaleFactor() const noexcept;

    inline void SetDeviceScaleFactor(float) noexcept;

    KRYS_NODISCARD inline bool UseSVGZoomRulesForLength() const noexcept;

    inline void SetUseSVGZoomRulesForLength(bool) noexcept;

    KRYS_NODISCARD inline float UsedZoom() const noexcept;

    KRYS_NODISCARD inline bool SetUsedZoom(float) noexcept;

    KRYS_NODISCARD inline style::ZoomFactor UsedZoomForLength() const noexcept;

    // MARK: - Fonts

    KRYS_NODISCARD inline const FontCascade &GetFontCascade() const noexcept;

    inline FontCascade &MutableFontCascadeWithoutUpdate() noexcept;

    inline void SetFontCascade(FontCascade) noexcept;

    KRYS_NODISCARD inline const FontCascadeDescription &GetFontDescription() const noexcept;

    inline FontCascadeDescription &MutableFontDescriptionWithoutUpdate() noexcept;

    inline void SetFontDescription(FontCascadeDescription &&) noexcept;

    KRYS_NODISCARD inline bool SetFontDescriptionWithoutUpdate(FontCascadeDescription &&) noexcept;

    KRYS_NODISCARD inline const FontMetrics &MetricsOfPrimaryFont() const noexcept;

    KRYS_NODISCARD inline std::pair<FontOrientation, NonCJKGlyphOrientation>
      FontAndGlyphOrientation() noexcept;

    KRYS_NODISCARD inline float ComputedFontSize() const noexcept;

    KRYS_NODISCARD inline css::computed::ContentLanguage ComputedLocale() const noexcept;

    KRYS_NODISCARD inline const css::computed::LineHeight &SpecifiedLineHeight() const noexcept;

    inline void SetLetterSpacingFromAnimation(css::computed::LetterSpacing) noexcept;

    inline void SetWordSpacingFromAnimation(css::computed::WordSpacing) noexcept;

    inline void SynchronizeLetterSpacingWithFontCascade() noexcept;

    inline void SynchronizeLetterSpacingWithFontCascadeWithoutUpdate() noexcept;

    inline void SynchronizeWordSpacingWithFontCascade() noexcept;

    inline void SynchronizeWordSpacingWithFontCascadeWithoutUpdate() noexcept;

    KRYS_NODISCARD inline float UsedLetterSpacing() const noexcept;

    KRYS_NODISCARD inline float UsedWordSpacing() const noexcept;

    // MARK: Writing Modes

    // FIXME: Rename to something that doesn't conflict with a property name.
    // Aggregates `writing-mode`, `direction` and `text-orientation`.
    KRYS_NODISCARD WritingMode GetWritingMode() const noexcept
    {
      return _computedStyle.GetWritingMode();
    }

    // FIXME: *Deprecated* Deprecated due to confusion between physical inline directions and bidi /
    // line-relative directions.
    KRYS_NODISCARD bool IsLeftToRightDirection() const noexcept
    {
      return GetWritingMode().IsBidiLTR();
    }

    // MARK: Aggregates

    inline css::computed::Animations &EnsureAnimations() noexcept;

    inline css::computed::BackgroundLayers &EnsureBackgroundLayers() noexcept;

    inline css::computed::MaskLayers &EnsureMaskLayers() noexcept;

    inline css::computed::Transitions &EnsureTransitions() noexcept;

    KRYS_NODISCARD inline const BorderData &Border() const noexcept;

    KRYS_NODISCARD inline const BorderValue &BorderBottom() const noexcept;

    KRYS_NODISCARD inline const BorderValue &BorderLeft() const noexcept;

    KRYS_NODISCARD inline const BorderValue &BorderRight() const noexcept;

    KRYS_NODISCARD inline const BorderValue &BorderTop() const noexcept;

    KRYS_NODISCARD inline const BorderValue &ColumnRule() const noexcept;

    KRYS_NODISCARD inline const OutlineValue &Outline() const noexcept;

    KRYS_NODISCARD inline const css::computed::Animations &Animations() const noexcept;

    KRYS_NODISCARD inline const css::computed::BackgroundLayers &BackgroundLayers() const noexcept;

    KRYS_NODISCARD inline const css::computed::BorderImage &BorderImage() const noexcept;

    KRYS_NODISCARD inline const css::computed::BorderRadius &BorderRadii() const noexcept;

    KRYS_NODISCARD inline const css::computed::InsetBox &GetInsetBox() const noexcept;

    KRYS_NODISCARD inline const css::computed::MarginBox &GetMarginBox() const noexcept;

    KRYS_NODISCARD inline const css::computed::MaskBorder &MaskBorder() const noexcept;

    KRYS_NODISCARD inline const css::computed::MaskLayers &MaskLayers() const noexcept;

    KRYS_NODISCARD inline const css::computed::PaddingBox &GetPaddingBox() const noexcept;

    KRYS_NODISCARD inline const css::computed::PerspectiveOrigin &PerspectiveOrigin() const noexcept;

    KRYS_NODISCARD inline const css::computed::ScrollMarginBox &GetScrollMarginBox() const noexcept;

    KRYS_NODISCARD inline const css::computed::ScrollPaddingBox &GetScrollPaddingBox() const noexcept;

    KRYS_NODISCARD inline const css::computed::ScrollTimelines &GetScrollTimelines() const noexcept;

    KRYS_NODISCARD inline const css::computed::TransformOrigin &TransformOrigin() const noexcept;

    KRYS_NODISCARD inline const css::computed::Transitions &Transitions() const noexcept;

    KRYS_NODISCARD inline const css::computed::ViewTimelines &GetViewTimelines() const noexcept;

    KRYS_NODISCARD inline css::computed::LineWidthBox BorderWidth() const noexcept;

    inline void SetBackgroundLayers(css::computed::BackgroundLayers &&) noexcept;

    inline void SetBorderImage(css::computed::BorderImage &&) noexcept;

    inline void SetBorderRadius(css::computed::BorderRadiusValue &&) noexcept;

    inline void SetBorderTop(BorderValue &&) noexcept;

    inline void SetBorderRight(BorderValue &&) noexcept;

    inline void SetBorderBottom(BorderValue &&) noexcept;

    inline void SetBorderLeft(BorderValue &&) noexcept;

    inline void SetInsetBox(css::computed::InsetBox &&) noexcept;

    inline void SetMarginBox(css::computed::MarginBox &&) noexcept;

    inline void SetMaskBorder(css::computed::MaskBorder &&) noexcept;

    inline void SetMaskLayers(css::computed::MaskLayers &&) noexcept;

    inline void SetPaddingBox(css::computed::PaddingBox &&) noexcept;

    inline void SetPerspectiveOrigin(css::computed::PerspectiveOrigin &&) noexcept;

    inline void SetTransformOrigin(css::computed::TransformOrigin &&) noexcept;

    // MARK: - Properties/descriptors that are not yet generated

    // `caret-color`
    KRYS_NODISCARD inline const css::computed::Color &CaretColor() const noexcept;

    KRYS_NODISCARD inline bool HasAutoCaretColor() const noexcept;

    inline void SetCaretColor(css::computed::Color &&) noexcept;

    inline void SetHasAutoCaretColor() noexcept;

    // `cursor`
    KRYS_NODISCARD inline css::computed::CursorType GetCursorType() const noexcept;

    // `counter-*`
    KRYS_NODISCARD inline const CounterDirectiveLists &GetCounterDirectives() const noexcept;

    inline CounterDirectiveLists &AccessCounterDirectives() noexcept;

    using NonInheritedFlags = style::ComputedStyle::NonInheritedFlags;
    using InheritedFlags = style::ComputedStyle::InheritedFlags;

    const StyleNonInheritedData &NonInheritedData() const
    {
      return _computedStyle.NonInheritedData();
    }

    const NonInheritedFlags &GetNonInheritedFlags() const
    {
      return _computedStyle.GetNonInheritedFlags();
    }

    const StyleRareInheritedData &RareInheritedData() const
    {
      return _computedStyle.RareInheritedData();
    }

    const StyleInheritedData &InheritedData() const
    {
      return _computedStyle.InheritedData();
    }

    const InheritedFlags &GetInheritedFlags() const
    {
      return _computedStyle.GetInheritedFlags();
    }

    const SVGRenderStyle &SvgStyle() const
    {
      return _computedStyle.SvgStyle();
    }

    const style::ComputedStyle &ComputedStyle() const
    {
      return _computedStyle;
    }

  protected:
    friend class RenderStyle;

    enum CloneTag
    {
      Clone,
    };

    enum CreateDefaultStyleTag
    {
      CreateDefaultStyle,
    };

    RenderStyleBase(RenderStyleBase &&) noexcept;

    RenderStyleBase &operator=(RenderStyleBase &&) noexcept;

    explicit RenderStyleBase(CreateDefaultStyleTag) noexcept;

    RenderStyleBase(const RenderStyleBase &, CloneTag) noexcept;

    RenderStyleBase(RenderStyleBase &, RenderStyleBase &&) noexcept;

    style::ComputedStyle _computedStyle;
  };
}
