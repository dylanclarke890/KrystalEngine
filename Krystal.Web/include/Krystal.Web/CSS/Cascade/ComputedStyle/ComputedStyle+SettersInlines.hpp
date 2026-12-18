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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"
#include "Krystal.Web/CSS/Values/Used/Numbers/Number.hpp"

namespace krys::web::css
{
  /// @brief Whether a stored value equals one being set, where a flag stored in an integer bit-field is set
  /// from a `bool`.
  template <typename T, typename U>
  KRYS_NODISCARD constexpr bool CompareEqual(const T &stored, const U &value) noexcept
  {
    if constexpr (SameType<U, bool> && !SameType<T, bool>)
    {
      return static_cast<bool>(stored) == value;
    }
    else
    {
      return stored == value;
    }
  }

#pragma region Element state

  inline void ComputedStyle::SetIsLink(bool isLink) noexcept
  {
    _nonInheritedFlags.IsLink = isLink;
  }

  inline void ComputedStyle::SetEmptyState(bool emptyState) noexcept
  {
    _nonInheritedFlags.EmptyState = emptyState;
  }

  inline void ComputedStyle::SetFirstChildState() noexcept
  {
    _nonInheritedFlags.FirstChildState = true;
  }

  inline void ComputedStyle::SetLastChildState() noexcept
  {
    _nonInheritedFlags.LastChildState = true;
  }

#pragma endregion

#pragma region What the style depends on

  // Each of these is only ever turned on, by the cascade, so they're written without first reading them.

  inline void ComputedStyle::SetUsesViewportUnits() noexcept
  {
    _nonInheritedFlags.UsesViewportUnits = true;
  }

  inline void ComputedStyle::SetUsesContainerUnits() noexcept
  {
    _nonInheritedFlags.UsesContainerUnits = true;
  }

  inline void ComputedStyle::SetUsesTreeCountingFunctions() noexcept
  {
    _nonInheritedFlags.UsesTreeCountingFunctions = true;
  }

  inline void ComputedStyle::SetHasExplicitlyInheritedProperties() noexcept
  {
    _nonInheritedFlags.HasExplicitlyInheritedProperties = true;
  }

  inline void ComputedStyle::SetDisallowsInheritanceFastPath() noexcept
  {
    _nonInheritedFlags.DisallowsInheritanceFastPath = true;
  }

  // The rest are in shared groups, which are only copied to write a value they don't have yet.

  inline void ComputedStyle::SetUsesAnchorFunctions() noexcept
  {
    if (!_nonInheritedData->UsesAnchorFunctions)
    {
      _nonInheritedData.Access().UsesAnchorFunctions = true;
    }
  }

  inline void ComputedStyle::SetAnchorFunctionScrollCompensatedAxes(EnumSet<BoxAxis> axes) noexcept
  {
    if (_nonInheritedData->AnchorFunctionScrollCompensatedAxes != axes.ToRaw())
    {
      _nonInheritedData.Access().AnchorFunctionScrollCompensatedAxes = axes.ToRaw();
    }
  }

  inline void ComputedStyle::SetHasDisplayAffectedByAnimations() noexcept
  {
    if (!_nonInheritedData->HasDisplayAffectedByAnimations)
    {
      _nonInheritedData.Access().HasDisplayAffectedByAnimations = true;
    }
  }

  inline void ComputedStyle::SetHasAttrContent() noexcept
  {
    if (!_nonInheritedData->HasAttrContent)
    {
      _nonInheritedData.Access().HasAttrContent = true;
    }
  }

#pragma endregion

#pragma region Used values

  inline void ComputedStyle::SetEffectiveDisplay(computed::Display display) noexcept
  {
    if (DisplayNonInheritedData().EffectiveDisplay != display)
    {
      MutableDisplayNonInheritedData().EffectiveDisplay = display;
    }
  }

  inline void ComputedStyle::SetUsedAppearance(computed::Appearance appearance) noexcept
  {
    if (UsedUINonInheritedData().Appearance != appearance)
    {
      MutableUsedUINonInheritedData().Appearance = appearance;
    }
  }

  inline void ComputedStyle::SetUsedContentVisibility(computed::ContentVisibility contentVisibility) noexcept
  {
    if (UsedContainInheritedData().ContentVisibility != contentVisibility)
    {
      MutableUsedContainInheritedData().ContentVisibility = contentVisibility;
    }
  }

  inline void ComputedStyle::SetUsedTouchAction(computed::TouchAction touchAction) noexcept
  {
    if (UsedPointerEventsInheritedData().TouchAction != touchAction)
    {
      MutableUsedPointerEventsInheritedData().TouchAction = touchAction;
    }
  }

  inline void ComputedStyle::SetIgnoresFloat(bool ignores) noexcept
  {
    if (UsedCSS2NonInheritedData().IgnoresFloat != ignores)
    {
      MutableUsedCSS2NonInheritedData().IgnoresFloat = ignores;
    }
  }

  inline void ComputedStyle::SetUsedZIndex(computed::ZIndex zIndex) noexcept
  {
    if (UsedCSS2NonInheritedData().ZIndex != zIndex)
    {
      MutableUsedCSS2NonInheritedData().ZIndex = zIndex;
    }
  }

  inline void ComputedStyle::SetEffectiveInert(bool inert) noexcept
  {
    if (_inheritedData->EffectiveInert != inert)
    {
      _inheritedData.Access().EffectiveInert = inert;
    }
  }

  inline void ComputedStyle::SetIsForceHidden() noexcept
  {
    if (!_inheritedData->IsForceHidden)
    {
      _inheritedData.Access().IsForceHidden = true;
    }
  }

  inline void ComputedStyle::SetAutoRevealsWhenFound() noexcept
  {
    if (!_inheritedData->AutoRevealsWhenFound)
    {
      _inheritedData.Access().AutoRevealsWhenFound = true;
    }
  }

  inline void ComputedStyle::SetInsideSubmitButton(bool inside) noexcept
  {
    if (_inheritedData->InsideSubmitButton != inside)
    {
      _inheritedData.Access().InsideSubmitButton = inside;
    }
  }

  inline void ComputedStyle::SetLineBoxSizing(web::LineBoxSizing sizing) noexcept
  {
    if (_inheritedData->LineBoxSizing != ToUnderlying(sizing))
    {
      _inheritedData.Access().LineBoxSizing = ToUnderlying(sizing);
    }
  }

  inline void ComputedStyle::SetUsedPositionOptionIndex(Maybe<size_t> index) noexcept
  {
    if (UsedAnchorPositionNonInheritedData().PositionOptionIndex != index)
    {
      MutableUsedAnchorPositionNonInheritedData().PositionOptionIndex = index;
    }
  }

  inline void ComputedStyle::SetNativeAppearanceDisabled(bool disabled) noexcept
  {
    if (_nonInheritedData->NativeAppearanceDisabled != disabled)
    {
      _nonInheritedData.Access().NativeAppearanceDisabled = disabled;
    }
  }

  inline void ComputedStyle::SetIsPopoverInvoker() noexcept
  {
    if (!_nonInheritedData->IsPopoverInvoker)
    {
      _nonInheritedData.Access().IsPopoverInvoker = true;
    }
  }

#pragma endregion

#pragma region Pseudo-elements

  inline void ComputedStyle::SetHasPseudoStyles(EnumSet<css::PseudoElementType> types) noexcept
  {
    krys_debug_assert(types);
    krys_debug_assert(types.ContainsOnly(css::AllPublicPseudoElementTypes));
    _nonInheritedFlags.PseudoBits = types.ToRaw();
  }

  inline void ComputedStyle::SetPseudoElementIdentifier(Maybe<PseudoElementIdentifier> identifier) noexcept
  {
    // The type is stored plus one, so that 0 is an element's style.
    _nonInheritedFlags.PseudoElementType = identifier ? ToUnderlying(identifier->Type) + 1 : 0;
    auto nameArgument = identifier ? krys::move(identifier->NameArgument) : CSSOMStringAtom {null};
    if (_nonInheritedData->PseudoElementNameArgument != nameArgument)
    {
      _nonInheritedData.Access().PseudoElementNameArgument = krys::move(nameArgument);
    }
  }

#pragma endregion

#pragma region Zoom

  inline void ComputedStyle::SetDeviceScaleFactor(float factor) noexcept
  {
    if (_inheritedData->DeviceScaleFactor != factor)
    {
      _inheritedData.Access().DeviceScaleFactor = factor;
    }
  }

  inline void ComputedStyle::SetUseSVGZoomRulesForLength(bool use) noexcept
  {
    if (_nonInheritedData->UseSVGZoomRulesForLength != use)
    {
      _nonInheritedData.Access().UseSVGZoomRulesForLength = use;
    }
  }

  inline bool ComputedStyle::SetUsedZoom(float zoom) noexcept
  {
    if (UsedViewportInheritedData().Zoom == zoom)
    {
      return false;
    }
    MutableUsedViewportInheritedData().Zoom = zoom;
    return true;
  }

#pragma endregion

#pragma region Fonts

  template <typename TUpdate>
  void ComputedStyle::UpdateFontDescription(TUpdate update) noexcept
  {
    auto description = GetFontDescription();
    update(description);
    SetFontDescription(krys::move(description));
  }

#pragma endregion

#pragma region Values of several properties

  // The `Ensure` accessors return a value to change in place, copying the groups it's in if they're shared.

  inline computed::Animations &ComputedStyle::EnsureAnimations() noexcept
  {
    return MutableAnimationsNonInheritedData().Animations.Access();
  }

  inline computed::Transitions &ComputedStyle::EnsureTransitions() noexcept
  {
    return MutableTransitionsNonInheritedData().Transitions.Access();
  }

  inline computed::BackgroundLayers &ComputedStyle::EnsureBackgroundLayers() noexcept
  {
    return MutableBackgroundsNonInheritedData().BackgroundLayers.Access();
  }

  inline void ComputedStyle::SetBackgroundLayers(computed::BackgroundLayers layers) noexcept
  {
    if (BackgroundsNonInheritedData().BackgroundLayers != layers)
    {
      MutableBackgroundsNonInheritedData().BackgroundLayers = krys::move(layers);
    }
  }

  inline computed::MaskLayers &ComputedStyle::EnsureMaskLayers() noexcept
  {
    return MutableMaskingNonInheritedData().MaskLayers.Access();
  }

  inline void ComputedStyle::SetMaskLayers(computed::MaskLayers layers) noexcept
  {
    if (MaskingNonInheritedData().MaskLayers != layers)
    {
      MutableMaskingNonInheritedData().MaskLayers = krys::move(layers);
    }
  }

  inline void ComputedStyle::SetBorderTop(computed::BorderSide side) noexcept
  {
    if (BordersNonInheritedData().BorderTop != side)
    {
      MutableBordersNonInheritedData().BorderTop = krys::move(side);
    }
  }

  inline void ComputedStyle::SetBorderRight(computed::BorderSide side) noexcept
  {
    if (BordersNonInheritedData().BorderRight != side)
    {
      MutableBordersNonInheritedData().BorderRight = krys::move(side);
    }
  }

  inline void ComputedStyle::SetBorderBottom(computed::BorderSide side) noexcept
  {
    if (BordersNonInheritedData().BorderBottom != side)
    {
      MutableBordersNonInheritedData().BorderBottom = krys::move(side);
    }
  }

  inline void ComputedStyle::SetBorderLeft(computed::BorderSide side) noexcept
  {
    if (BordersNonInheritedData().BorderLeft != side)
    {
      MutableBordersNonInheritedData().BorderLeft = krys::move(side);
    }
  }

  inline void ComputedStyle::SetBorderRadius(computed::BorderRadiusValue radius) noexcept
  {
    const auto &radii = BordersNonInheritedData().BorderRadii;
    if (radii.TopLeft() == radius && radii.TopRight() == radius && radii.BottomRight() == radius
        && radii.BottomLeft() == radius)
    {
      return;
    }
    auto &writable = MutableBordersNonInheritedData().BorderRadii;
    writable.TopLeft() = radius;
    writable.TopRight() = radius;
    writable.BottomRight() = radius;
    writable.BottomLeft() = krys::move(radius);
  }

  inline void ComputedStyle::SetBorderImage(computed::BorderImage image) noexcept
  {
    if (BordersNonInheritedData().BorderImage != image)
    {
      MutableBordersNonInheritedData().BorderImage = krys::move(image);
    }
  }

  inline void ComputedStyle::SetMaskBorder(computed::MaskBorder maskBorder) noexcept
  {
    if (MaskingNonInheritedData().MaskBorder != maskBorder)
    {
      MutableMaskingNonInheritedData().MaskBorder = krys::move(maskBorder);
    }
  }

  inline void ComputedStyle::SetInsetBox(computed::InsetBox box) noexcept
  {
    if (PositionNonInheritedData().Inset != box)
    {
      MutablePositionNonInheritedData().Inset = krys::move(box);
    }
  }

  inline void ComputedStyle::SetMarginBox(computed::MarginBox box) noexcept
  {
    if (BoxNonInheritedData().Margin != box)
    {
      MutableBoxNonInheritedData().Margin = krys::move(box);
    }
  }

  inline void ComputedStyle::SetPaddingBox(computed::PaddingBox box) noexcept
  {
    if (BoxNonInheritedData().Padding != box)
    {
      MutableBoxNonInheritedData().Padding = krys::move(box);
    }
  }

#pragma endregion

  // MARK: - Module data

  inline computed::AlignNonInheritedData &ComputedStyle::MutableAlignNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Align;
  }

  inline computed::AnchorPositionNonInheritedData &
    ComputedStyle::MutableAnchorPositionNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().AnchorPosition.Access();
  }

  inline computed::AnimationsNonInheritedData &ComputedStyle::MutableAnimationsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Animations;
  }

  inline computed::BackgroundsNonInheritedData &ComputedStyle::MutableBackgroundsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Backgrounds;
  }

  inline computed::BordersNonInheritedData &ComputedStyle::MutableBordersNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Borders.Access();
  }

  inline computed::BoxNonInheritedData &ComputedStyle::MutableBoxNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Box;
  }

  inline computed::BreakInheritedData &ComputedStyle::MutableBreakInheritedData() noexcept
  {
    return _inheritedData.Access().Break;
  }

  inline computed::BreakNonInheritedData &ComputedStyle::MutableBreakNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Break;
  }

  inline computed::ColorAdjustInheritedData &ComputedStyle::MutableColorAdjustInheritedData() noexcept
  {
    return _inheritedData.Access().ColorAdjust;
  }

  inline computed::ColorHDRInheritedData &ComputedStyle::MutableColorHDRInheritedData() noexcept
  {
    return _inheritedData.Access().ColorHDR;
  }

  inline computed::ColorNonInheritedData &ComputedStyle::MutableColorNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Color;
  }

  inline computed::CompositingNonInheritedData &ComputedStyle::MutableCompositingNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Compositing;
  }

  inline computed::ContainNonInheritedData &ComputedStyle::MutableContainNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Contain;
  }

  inline computed::ContentInheritedData &ComputedStyle::MutableContentInheritedData() noexcept
  {
    return _inheritedData.Access().Content;
  }

  inline computed::ContentNonInheritedData &ComputedStyle::MutableContentNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Content;
  }

  inline computed::CSS2NonInheritedData &ComputedStyle::MutableCSS2NonInheritedData() noexcept
  {
    return _nonInheritedData.Access().CSS2;
  }

  inline computed::DisplayNonInheritedData &ComputedStyle::MutableDisplayNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Display;
  }

  inline computed::FillStrokeInheritedData &ComputedStyle::MutableFillStrokeInheritedData() noexcept
  {
    return _inheritedData.Access().FillStroke.Access();
  }

  inline computed::FilterEffectsInheritedData &ComputedStyle::MutableFilterEffectsInheritedData() noexcept
  {
    return _inheritedData.Access().FilterEffects;
  }

  inline computed::FilterEffectsNonInheritedData &
    ComputedStyle::MutableFilterEffectsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().FilterEffects;
  }

  inline computed::FlexboxNonInheritedData &ComputedStyle::MutableFlexboxNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Flexbox;
  }

  inline computed::FontsInheritedData &ComputedStyle::MutableFontsInheritedData() noexcept
  {
    return _inheritedData.Access().Fonts;
  }

  inline computed::FormsNonInheritedData &ComputedStyle::MutableFormsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Forms;
  }

  inline computed::GapsNonInheritedData &ComputedStyle::MutableGapsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Gaps;
  }

  inline computed::GridNonInheritedData &ComputedStyle::MutableGridNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Grid.Access();
  }

  inline computed::ImagesInheritedData &ComputedStyle::MutableImagesInheritedData() noexcept
  {
    return _inheritedData.Access().Images;
  }

  inline computed::ImagesNonInheritedData &ComputedStyle::MutableImagesNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Images;
  }

  inline computed::InlineInheritedData &ComputedStyle::MutableInlineInheritedData() noexcept
  {
    return _inheritedData.Access().Inline;
  }

  inline computed::InlineNonInheritedData &ComputedStyle::MutableInlineNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Inline;
  }

  inline computed::ListsInheritedData &ComputedStyle::MutableListsInheritedData() noexcept
  {
    return _inheritedData.Access().Lists;
  }

  inline computed::ListsNonInheritedData &ComputedStyle::MutableListsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Lists;
  }

  inline computed::MaskingInheritedData &ComputedStyle::MutableMaskingInheritedData() noexcept
  {
    return _inheritedData.Access().Masking;
  }

  inline computed::MaskingNonInheritedData &ComputedStyle::MutableMaskingNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Masking.Access();
  }

  inline computed::MathMLInheritedData &ComputedStyle::MutableMathMLInheritedData() noexcept
  {
    return _inheritedData.Access().MathML;
  }

  inline computed::MotionNonInheritedData &ComputedStyle::MutableMotionNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Motion;
  }

  inline computed::MulticolNonInheritedData &ComputedStyle::MutableMulticolNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Multicol;
  }

  inline computed::OverflowInheritedData &ComputedStyle::MutableOverflowInheritedData() noexcept
  {
    return _inheritedData.Access().Overflow;
  }

  inline computed::OverflowNonInheritedData &ComputedStyle::MutableOverflowNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Overflow;
  }

  inline computed::OverscrollNonInheritedData &ComputedStyle::MutableOverscrollNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Overscroll;
  }

  inline computed::PointerEventsNonInheritedData &
    ComputedStyle::MutablePointerEventsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().PointerEvents;
  }

  inline computed::PositionNonInheritedData &ComputedStyle::MutablePositionNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Position;
  }

  inline computed::RhythmNonInheritedData &ComputedStyle::MutableRhythmNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Rhythm;
  }

  inline computed::RubyInheritedData &ComputedStyle::MutableRubyInheritedData() noexcept
  {
    return _inheritedData.Access().Ruby;
  }

  inline computed::ScrollAnchoringNonInheritedData &
    ComputedStyle::MutableScrollAnchoringNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().ScrollAnchoring;
  }

  inline computed::ScrollAnimationsNonInheritedData &
    ComputedStyle::MutableScrollAnimationsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().ScrollAnimations.Access();
  }

  inline computed::ScrollbarsInheritedData &ComputedStyle::MutableScrollbarsInheritedData() noexcept
  {
    return _inheritedData.Access().Scrollbars;
  }

  inline computed::ScrollbarsNonInheritedData &ComputedStyle::MutableScrollbarsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Scrollbars;
  }

  inline computed::ScrollSnapNonInheritedData &ComputedStyle::MutableScrollSnapNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().ScrollSnap;
  }

  inline computed::ShapesNonInheritedData &ComputedStyle::MutableShapesNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Shapes;
  }

  inline computed::SizingNonInheritedData &ComputedStyle::MutableSizingNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Sizing;
  }

  inline computed::SpeechInheritedData &ComputedStyle::MutableSpeechInheritedData() noexcept
  {
    return _inheritedData.Access().Speech;
  }

  inline computed::SVGInheritedData &ComputedStyle::MutableSVGInheritedData() noexcept
  {
    return _inheritedData.Access().SVG.Access();
  }

  inline computed::SVGNonInheritedData &ComputedStyle::MutableSVGNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().SVG.Access();
  }

  inline computed::TablesInheritedData &ComputedStyle::MutableTablesInheritedData() noexcept
  {
    return _inheritedData.Access().Tables;
  }

  inline computed::TablesNonInheritedData &ComputedStyle::MutableTablesNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Tables;
  }

  inline computed::TextDecorationInheritedData &ComputedStyle::MutableTextDecorationInheritedData() noexcept
  {
    return _inheritedData.Access().TextDecoration;
  }

  inline computed::TextDecorationNonInheritedData &
    ComputedStyle::MutableTextDecorationNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().TextDecoration;
  }

  inline computed::TextInheritedData &ComputedStyle::MutableTextInheritedData() noexcept
  {
    return _inheritedData.Access().Text;
  }

  inline computed::TextNonInheritedData &ComputedStyle::MutableTextNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Text;
  }

  inline computed::TransformsNonInheritedData &ComputedStyle::MutableTransformsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Transforms.Access();
  }

  inline computed::TransitionsNonInheritedData &ComputedStyle::MutableTransitionsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Transitions;
  }

  inline computed::UIInheritedData &ComputedStyle::MutableUIInheritedData() noexcept
  {
    return _inheritedData.Access().UI;
  }

  inline computed::UINonInheritedData &ComputedStyle::MutableUINonInheritedData() noexcept
  {
    return _nonInheritedData.Access().UI;
  }

  inline used::AnchorPositionNonInheritedData &
    ComputedStyle::MutableUsedAnchorPositionNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().UsedAnchorPosition;
  }

  inline used::ContainInheritedData &ComputedStyle::MutableUsedContainInheritedData() noexcept
  {
    return _inheritedData.Access().UsedContain;
  }

  inline used::CSS2NonInheritedData &ComputedStyle::MutableUsedCSS2NonInheritedData() noexcept
  {
    return _nonInheritedData.Access().UsedCSS2;
  }

  inline used::PointerEventsInheritedData &ComputedStyle::MutableUsedPointerEventsInheritedData() noexcept
  {
    return _inheritedData.Access().UsedPointerEvents;
  }

  inline used::ScrollAnimationsNonInheritedData &
    ComputedStyle::MutableUsedScrollAnimationsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().UsedScrollAnimations;
  }

  inline used::TextDecorationInheritedData &ComputedStyle::MutableUsedTextDecorationInheritedData() noexcept
  {
    return _inheritedData.Access().UsedTextDecoration;
  }

  inline used::UINonInheritedData &ComputedStyle::MutableUsedUINonInheritedData() noexcept
  {
    return _nonInheritedData.Access().UsedUI;
  }

  inline used::ViewportInheritedData &ComputedStyle::MutableUsedViewportInheritedData() noexcept
  {
    return _inheritedData.Access().UsedViewport;
  }

  inline computed::ViewportNonInheritedData &ComputedStyle::MutableViewportNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().Viewport;
  }

  inline computed::WillChangeNonInheritedData &ComputedStyle::MutableWillChangeNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().WillChange;
  }

  inline computed::WritingModesInheritedData &ComputedStyle::MutableWritingModesInheritedData() noexcept
  {
    return _inheritedData.Access().WritingModes;
  }

  inline computed::WritingModesNonInheritedData &ComputedStyle::MutableWritingModesNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().WritingModes;
  }

  inline bool ComputedStyle::SetDirection(text::TextDirection bidiDirection) noexcept
  {
    if (GetWritingMode().ComputedTextDirection() == bidiDirection)
    {
      return false;
    }
    MutableWritingModesInheritedData().WritingMode.SetTextDirection(bidiDirection);
    return true;
  }

  inline bool ComputedStyle::SetTextOrientation(TextOrientation textOrientation) noexcept
  {
    if (GetWritingMode().ComputedTextOrientation() == textOrientation)
    {
      return false;
    }
    MutableWritingModesInheritedData().WritingMode.SetTextOrientation(textOrientation);
    return true;
  }

  inline bool ComputedStyle::SetWritingMode(StyleWritingMode mode) noexcept
  {
    if (GetWritingMode().ComputedWritingMode() == mode)
    {
      return false;
    }
    MutableWritingModesInheritedData().WritingMode.SetWritingMode(mode);
    return true;
  }

  inline bool ComputedStyle::SetZoom(computed::Zoom zoom) noexcept
  {
    // Clamp the effective zoom value to avoid overflow in derived computations.
    // This matches other engines values for compatibility.
    constexpr float minEffectiveZoom = 1e-6f;
    constexpr float maxEffectiveZoom = 1e6f;
    std::ignore =
      SetUsedZoom(ClampTo<float>(UsedZoom() * css::ToUsed<float>(zoom), minEffectiveZoom, maxEffectiveZoom));

    if (CompareEqual(ViewportNonInheritedData().Zoom, zoom))
    {
      return false;
    }
    MutableViewportNonInheritedData().Zoom = zoom;
    return true;
  }

  // FIXME: Support properties that set more than one value when set.

  inline void ComputedStyle::SetAppearance(computed::Appearance appearance) noexcept
  {
    if (UINonInheritedData().Appearance != appearance || UsedUINonInheritedData().Appearance != appearance)
    {
      MutableUINonInheritedData().Appearance = appearance;
      MutableUsedUINonInheritedData().Appearance = appearance;
    }
  }

  inline void ComputedStyle::SetMixBlendMode(css::computed::MixBlendMode mode) noexcept
  {
    if (CompositingNonInheritedData().MixBlendMode != mode)
    {
      MutableCompositingNonInheritedData().MixBlendMode = mode;
    }

    bool isInSubtree = mode != computed::MixBlendMode::Normal;
    if (_inheritedData->IsInSubtreeWithBlendMode != isInSubtree)
    {
      _inheritedData.Access().IsInSubtreeWithBlendMode = isInSubtree;
    }
  }

  inline void ComputedStyle::SetDisplay(computed::Display value) noexcept
  {
    if (DisplayNonInheritedData().OriginalDisplay != value
        || DisplayNonInheritedData().EffectiveDisplay != value)
    {
      auto &data = MutableDisplayNonInheritedData();
      data.OriginalDisplay = value;
      data.EffectiveDisplay = value;
    }
  }

  inline void ComputedStyle::SetCursor(computed::Cursor cursor) noexcept
  {
    if (UIInheritedData().Cursor != cursor)
    {
      MutableUIInheritedData().Cursor = krys::move(cursor);
    }
  }

  // MARK: Support Font properties

  inline void ComputedStyle::SetTextSpacingTrim(computed::TextSpacingTrim value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.SpacingTrim = value.Platform(); });
  }

  inline void ComputedStyle::SetTextAutospace(computed::TextAutospace value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Autospace = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetFontSize(computed::FontSize value) noexcept
  {
    // size must be specifiedSize if Text Autosizing is enabled, but computedSize if text
    // zoom is enabled (if neither is enabled it's irrelevant as they're probably the same).
    float size = value.Value.UnresolvedValue();

    UpdateFontDescription(
      [&](FontCascadeDescription &font)
      {
        font.SpecifiedSize = size;
        font.SetComputedSize(size);
      });

    // Whenever the font size changes, letter-spacing and word-spacing, which are dependent on font-size, must
    // be re-synchronized.
    SynchronizeLetterSpacingWithFontCascade();
    SynchronizeWordSpacingWithFontCascade();
  }

  inline void ComputedStyle::SetFontSizeAdjust(computed::FontSizeAdjust sizeAdjust) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.SizeAdjust = sizeAdjust.Platform(); });
  }

  inline void ComputedStyle::SetFontOpticalSizing(computed::FontOpticalSizing opticalSizing) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.OpticalSizing = ConvertToPlatform(opticalSizing); });
  }

  inline void ComputedStyle::SetFontFamily(computed::FontFamily families) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Families = families.TakePlatform(); });
  }

  inline void ComputedStyle::SetFontFeatureSettings(computed::FontFeatureSettings settings) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.FeatureSettings = settings.TakePlatform(); });
  }

  inline void ComputedStyle::SetFontVariationSettings(computed::FontVariationSettings settings) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.VariationSettings = settings.TakePlatform(); });
  }

  inline void ComputedStyle::SetFontWeight(computed::FontWeight value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Selection.Weight = value.Platform(); });
  }

  inline void ComputedStyle::SetFontWidth(computed::FontWidth value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Selection.Width = value.Platform(); });
  }

  inline void ComputedStyle::SetFontStyle(computed::FontStyle style) noexcept
  {
    UpdateFontDescription(
      [&](FontCascadeDescription &font)
      {
        font.Selection.Slope = style.PlatformSlope();
        font.StyleAxis = style.PlatformAxis();
      });
  }

  inline void ComputedStyle::SetFontPalette(computed::FontPalette value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.Palette = value.TakePlatform(); });
  }

  inline void ComputedStyle::SetFontKerning(computed::FontKerning value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font) { font.FontKerning = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetFontSynthesisSmallCaps(computed::FontSynthesisSmallCaps value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Synthesis.SmallCaps = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetFontSynthesisStyle(computed::FontSynthesisStyle value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Synthesis.Style = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetFontSynthesisWeight(computed::FontSynthesisWeight value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Synthesis.Weight = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetFontVariantAlternates(computed::FontVariantAlternates value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Alternates = value.TakePlatform(); });
  }

  inline void ComputedStyle::SetFontVariantCaps(computed::FontVariantCaps value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Caps = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetFontVariantEastAsian(computed::FontVariantEastAsian value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetEastAsian(value.GetPlatform()); });
  }

  inline void ComputedStyle::SetFontVariantEmoji(computed::FontVariantEmoji value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Emoji = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetFontVariantLigatures(computed::FontVariantLigatures value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetLigatures(value.GetPlatform()); });
  }

  inline void ComputedStyle::SetFontVariantNumeric(computed::FontVariantNumeric value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.SetNumeric(value.GetPlatform()); });
  }

  inline void ComputedStyle::SetFontVariantPosition(computed::FontVariantPosition value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Variants.Position = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetLocale(computed::ContentLanguage value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.Locale = FontLocale {value.TakePlatform()}; });
  }

  inline void ComputedStyle::SetTextRendering(computed::TextRendering value) noexcept
  {
    UpdateFontDescription([&](FontCascadeDescription &font)
                          { font.RenderingMode = ConvertToPlatform(value); });
  }

  inline void ComputedStyle::SetColorScheme(css::computed::ColorScheme value) noexcept
  {
    if (value != ColorAdjustInheritedData().ColorScheme)
    {
      MutableColorAdjustInheritedData().ColorScheme = value;
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetColorScheme(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetColorScheme)
    {
      _nonInheritedData.Access().HasExplicitlySetColorScheme = value;
    }
  }

  inline void ComputedStyle::SetMathDepth(css::computed::MathDepth value) noexcept
  {
    if (value != MathMLInheritedData().MathDepth)
    {
      MutableMathMLInheritedData().MathDepth = value;
    }
  }

  inline void ComputedStyle::SetRubyPosition(css::computed::RubyPosition value) noexcept
  {
    if (value != RubyInheritedData().RubyPosition)
    {
      MutableRubyInheritedData().RubyPosition = value;
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetWritingMode(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetWritingMode)
    {
      _nonInheritedData.Access().HasExplicitlySetWritingMode = value;
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetDirection(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetDirection)
    {
      _nonInheritedData.Access().HasExplicitlySetDirection = value;
    }
  }

  inline void ComputedStyle::SetLetterSpacing(css::computed::LetterSpacing value) noexcept
  {
    if (value != FontsInheritedData().FontData->LetterSpacing)
    {
      MutableFontsInheritedData().FontData.Access().LetterSpacing = krys::move(value);
    }
  }

  inline void ComputedStyle::SetWordSpacing(css::computed::WordSpacing value) noexcept
  {
    if (value != FontsInheritedData().FontData->WordSpacing)
    {
      MutableFontsInheritedData().FontData.Access().WordSpacing = krys::move(value);
    }
  }

  inline void ComputedStyle::SetAccentColor(css::computed::AccentColor value) noexcept
  {
    if (value != UIInheritedData().AccentColor)
    {
      MutableUIInheritedData().AccentColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetAlignContent(css::computed::AlignContent value) noexcept
  {
    if (value != AlignNonInheritedData().AlignContent)
    {
      MutableAlignNonInheritedData().AlignContent = value;
    }
  }

  inline void ComputedStyle::SetAlignItems(css::computed::AlignItems value) noexcept
  {
    if (value != AlignNonInheritedData().AlignItems)
    {
      MutableAlignNonInheritedData().AlignItems = value;
    }
  }

  inline void ComputedStyle::SetAlignSelf(css::computed::AlignSelf value) noexcept
  {
    if (value != AlignNonInheritedData().AlignSelf)
    {
      MutableAlignNonInheritedData().AlignSelf = value;
    }
  }

  inline void ComputedStyle::SetAlignmentBaseline(css::computed::AlignmentBaseline value) noexcept
  {
    if (value != InlineNonInheritedData().AlignmentBaseline)
    {
      MutableInlineNonInheritedData().AlignmentBaseline = value;
    }
  }

  inline void ComputedStyle::SetAnchorNames(css::computed::AnchorName value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().AnchorNames)
    {
      MutableAnchorPositionNonInheritedData().AnchorNames = krys::move(value);
    }
  }

  inline void ComputedStyle::SetAnchorScope(css::computed::NameScope value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().AnchorScope)
    {
      MutableAnchorPositionNonInheritedData().AnchorScope = krys::move(value);
    }
  }

  inline void ComputedStyle::SetAspectRatio(css::computed::AspectRatio value) noexcept
  {
    if (value != SizingNonInheritedData().AspectRatio)
    {
      MutableSizingNonInheritedData().AspectRatio = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBackdropFilter(css::computed::Filter value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().BackdropFilter)
    {
      MutableFilterEffectsNonInheritedData().BackdropFilter = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBackfaceVisibility(css::computed::BackfaceVisibility value) noexcept
  {
    if (value != TransformsNonInheritedData().BackfaceVisibility)
    {
      MutableTransformsNonInheritedData().BackfaceVisibility = value;
    }
  }

  inline void ComputedStyle::SetBackgroundColor(css::computed::Color value) noexcept
  {
    if (value != BackgroundsNonInheritedData().BackgroundColor)
    {
      MutableBackgroundsNonInheritedData().BackgroundColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBaselineShift(css::computed::BaselineShift value) noexcept
  {
    if (value != InlineNonInheritedData().BaselineShift)
    {
      MutableInlineNonInheritedData().BaselineShift = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBlockEllipsis(css::computed::BlockEllipsis value) noexcept
  {
    if (value != OverflowInheritedData().BlockEllipsis)
    {
      MutableOverflowInheritedData().BlockEllipsis = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBlockStepAlign(css::computed::BlockStepAlign value) noexcept
  {
    if (value != RhythmNonInheritedData().BlockStepAlign)
    {
      MutableRhythmNonInheritedData().BlockStepAlign = value;
    }
  }

  inline void ComputedStyle::SetBlockStepInsert(css::computed::BlockStepInsert value) noexcept
  {
    if (value != RhythmNonInheritedData().BlockStepInsert)
    {
      MutableRhythmNonInheritedData().BlockStepInsert = value;
    }
  }

  inline void ComputedStyle::SetBlockStepRound(css::computed::BlockStepRound value) noexcept
  {
    if (value != RhythmNonInheritedData().BlockStepRound)
    {
      MutableRhythmNonInheritedData().BlockStepRound = value;
    }
  }

  inline void ComputedStyle::SetBlockStepSize(css::computed::BlockStepSize value) noexcept
  {
    if (value != RhythmNonInheritedData().BlockStepSize)
    {
      MutableRhythmNonInheritedData().BlockStepSize = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderCollapse(css::computed::BorderCollapse value) noexcept
  {
    if (value != TablesInheritedData().BorderCollapse)
    {
      MutableTablesInheritedData().BorderCollapse = value;
    }
  }

  inline void ComputedStyle::SetBorderImageOutset(css::computed::BorderImageOutset value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Outset)
    {
      MutableBordersNonInheritedData().BorderImage.Outset = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderImageRepeat(css::computed::BorderImageRepeat value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Repeat)
    {
      MutableBordersNonInheritedData().BorderImage.Repeat = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderImageSlice(css::computed::BorderImageSlice value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Slice)
    {
      MutableBordersNonInheritedData().BorderImage.Slice = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderImageSource(css::computed::BorderImageSource value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Source)
    {
      MutableBordersNonInheritedData().BorderImage.Source = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderImageWidth(css::computed::BorderImageWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderImage.Width)
    {
      MutableBordersNonInheritedData().BorderImage.Width = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderSpacing(css::computed::BorderSpacing value) noexcept
  {
    if (value != TablesInheritedData().BorderSpacing)
    {
      MutableTablesInheritedData().BorderSpacing = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBoxDecorationBreak(css::computed::BoxDecorationBreak value) noexcept
  {
    if (value != BreakNonInheritedData().BoxDecorationBreak)
    {
      MutableBreakNonInheritedData().BoxDecorationBreak = value;
    }
  }

  inline void ComputedStyle::SetBoxShadow(css::computed::BoxShadow value) noexcept
  {
    if (value != BordersNonInheritedData().BoxShadow)
    {
      MutableBordersNonInheritedData().BoxShadow = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBoxSizing(css::computed::BoxSizing value) noexcept
  {
    if (value != SizingNonInheritedData().BoxSizing)
    {
      MutableSizingNonInheritedData().BoxSizing = value;
    }
  }

  inline void ComputedStyle::SetBreakAfter(css::computed::BreakBetween value) noexcept
  {
    if (value != BreakNonInheritedData().BreakAfter)
    {
      MutableBreakNonInheritedData().BreakAfter = value;
    }
  }

  inline void ComputedStyle::SetBreakBefore(css::computed::BreakBetween value) noexcept
  {
    if (value != BreakNonInheritedData().BreakBefore)
    {
      MutableBreakNonInheritedData().BreakBefore = value;
    }
  }

  inline void ComputedStyle::SetBreakInside(css::computed::BreakInside value) noexcept
  {
    if (value != BreakNonInheritedData().BreakInside)
    {
      MutableBreakNonInheritedData().BreakInside = value;
    }
  }

  inline void ComputedStyle::SetCaptionSide(css::computed::CaptionSide value) noexcept
  {
    if (value != TablesInheritedData().CaptionSide)
    {
      MutableTablesInheritedData().CaptionSide = value;
    }
  }

  inline void ComputedStyle::SetCaretColor(css::computed::CaretColor value) noexcept
  {
    if (value != UIInheritedData().CaretColor)
    {
      MutableUIInheritedData().CaretColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetClear(css::computed::Clear value) noexcept
  {
    if (value != CSS2NonInheritedData().Clear)
    {
      MutableCSS2NonInheritedData().Clear = value;
    }
  }

  inline void ComputedStyle::SetClip(css::computed::Clip value) noexcept
  {
    if (value != MaskingNonInheritedData().Clip)
    {
      MutableMaskingNonInheritedData().Clip = krys::move(value);
    }
  }

  inline void ComputedStyle::SetClipPath(css::computed::ClipPath value) noexcept
  {
    if (value != MaskingNonInheritedData().ClipPath)
    {
      MutableMaskingNonInheritedData().ClipPath = krys::move(value);
    }
  }

  inline void ComputedStyle::SetClipRule(css::computed::ClipRule value) noexcept
  {
    if (value != MaskingInheritedData().ClipRule)
    {
      MutableMaskingInheritedData().ClipRule = value;
    }
  }

  inline void ComputedStyle::SetColor(Colour value) noexcept
  {
    if (value != _color)
    {
      _color = krys::move(value);
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetColor(bool value) noexcept
  {
    if (value != _inheritedFlags.HasExplicitlySetColor)
    {
      _inheritedFlags.HasExplicitlySetColor = value;
    }
  }

  inline void ComputedStyle::SetColorInterpolation(css::computed::ColorInterpolation value) noexcept
  {
    if (value != SVGInheritedData().ColorInterpolation)
    {
      MutableSVGInheritedData().ColorInterpolation = value;
    }
  }

  inline void ComputedStyle::SetColorInterpolationFilters(css::computed::ColorInterpolation value) noexcept
  {
    if (value != FilterEffectsInheritedData().ColorInterpolationFilters)
    {
      MutableFilterEffectsInheritedData().ColorInterpolationFilters = value;
    }
  }

  inline void ComputedStyle::SetColumnCount(css::computed::ColumnCount value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnCount)
    {
      MutableMulticolNonInheritedData().ColumnCount = value;
    }
  }

  inline void ComputedStyle::SetColumnFill(css::computed::ColumnFill value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnFill)
    {
      MutableMulticolNonInheritedData().ColumnFill = value;
    }
  }

  inline void ComputedStyle::SetColumnGap(css::computed::GapGutter value) noexcept
  {
    if (value != GapsNonInheritedData().ColumnGap)
    {
      MutableGapsNonInheritedData().ColumnGap = krys::move(value);
    }
  }

  inline void ComputedStyle::SetColumnRuleColor(css::computed::Color value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnRuleColor)
    {
      MutableMulticolNonInheritedData().ColumnRuleColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetColumnRuleStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnRuleStyle)
    {
      MutableMulticolNonInheritedData().ColumnRuleStyle = value;
    }
  }

  inline void ComputedStyle::SetColumnRuleWidth(css::computed::LineWidth value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnRuleWidth)
    {
      MutableMulticolNonInheritedData().ColumnRuleWidth = value;
    }
  }

  inline void ComputedStyle::SetColumnSpan(css::computed::ColumnSpan value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnSpan)
    {
      MutableMulticolNonInheritedData().ColumnSpan = value;
    }
  }

  inline void ComputedStyle::SetColumnWidth(css::computed::ColumnWidth value) noexcept
  {
    if (value != MulticolNonInheritedData().ColumnWidth)
    {
      MutableMulticolNonInheritedData().ColumnWidth = value;
    }
  }

  inline void ComputedStyle::SetContain(css::computed::Contain value) noexcept
  {
    if (value != ContainNonInheritedData().Contain)
    {
      MutableContainNonInheritedData().Contain = value;
    }
  }

  inline void ComputedStyle::SetContainerNames(css::computed::ContainerName value) noexcept
  {
    if (value != ContainNonInheritedData().ContainerNames)
    {
      MutableContainNonInheritedData().ContainerNames = krys::move(value);
    }
  }

  inline void ComputedStyle::SetContainerType(css::computed::ContainerType value) noexcept
  {
    if (value != ContainNonInheritedData().ContainerType)
    {
      MutableContainNonInheritedData().ContainerType = value;
    }
  }

  inline void ComputedStyle::SetCounterIncrement(css::computed::CounterIncrement value) noexcept
  {
    if (value != ListsNonInheritedData().Counters.Increment)
    {
      MutableListsNonInheritedData().Counters.Increment = krys::move(value);
    }
  }

  inline void ComputedStyle::SetCounterReset(css::computed::CounterReset value) noexcept
  {
    if (value != ListsNonInheritedData().Counters.Reset)
    {
      MutableListsNonInheritedData().Counters.Reset = krys::move(value);
    }
  }

  inline void ComputedStyle::SetCounterSet(css::computed::CounterSet value) noexcept
  {
    if (value != ListsNonInheritedData().Counters.Set)
    {
      MutableListsNonInheritedData().Counters.Set = krys::move(value);
    }
  }

  inline void ComputedStyle::SetContent(css::computed::Content value) noexcept
  {
    if (value != ContentNonInheritedData().Content)
    {
      MutableContentNonInheritedData().Content = krys::move(value);
    }
  }

  inline void ComputedStyle::SetContentVisibility(css::computed::ContentVisibility value) noexcept
  {
    if (value != ContainNonInheritedData().ContentVisibility)
    {
      MutableContainNonInheritedData().ContentVisibility = value;
    }
  }

  inline void ComputedStyle::SetOverflowContinue(css::computed::OverflowContinue value) noexcept
  {
    if (value != OverflowNonInheritedData().OverflowContinue)
    {
      MutableOverflowNonInheritedData().OverflowContinue = value;
    }
  }

  inline void ComputedStyle::SetCx(css::computed::SVGCenterCoordinateComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Cx)
    {
      MutableSVGNonInheritedData().Cx = krys::move(value);
    }
  }

  inline void ComputedStyle::SetCy(css::computed::SVGCenterCoordinateComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Cy)
    {
      MutableSVGNonInheritedData().Cy = krys::move(value);
    }
  }

  inline void ComputedStyle::SetD(css::computed::SVGPathData value) noexcept
  {
    if (value != SVGNonInheritedData().D)
    {
      MutableSVGNonInheritedData().D = krys::move(value);
    }
  }

  inline void ComputedStyle::SetDominantBaseline(css::computed::DominantBaseline value) noexcept
  {
    if (value != InlineInheritedData().DominantBaseline)
    {
      MutableInlineInheritedData().DominantBaseline = value;
    }
  }

  inline void ComputedStyle::SetDynamicRangeLimit(css::computed::DynamicRangeLimit value) noexcept
  {
    if (value != ColorHDRInheritedData().DynamicRangeLimit)
    {
      MutableColorHDRInheritedData().DynamicRangeLimit = krys::move(value);
    }
  }

  inline void ComputedStyle::SetEmptyCells(css::computed::EmptyCells value) noexcept
  {
    if (value != TablesInheritedData().EmptyCells)
    {
      MutableTablesInheritedData().EmptyCells = value;
    }
  }

  inline void ComputedStyle::SetFieldSizing(css::computed::FieldSizing value) noexcept
  {
    if (value != FormsNonInheritedData().FieldSizing)
    {
      MutableFormsNonInheritedData().FieldSizing = value;
    }
  }

  inline void ComputedStyle::SetFill(css::computed::SVGPaint value) noexcept
  {
    if (value != FillStrokeInheritedData().Fill)
    {
      MutableFillStrokeInheritedData().Fill = krys::move(value);
    }
  }

  inline void ComputedStyle::SetFillOpacity(css::computed::Opacity value) noexcept
  {
    if (value != FillStrokeInheritedData().FillOpacity)
    {
      MutableFillStrokeInheritedData().FillOpacity = value;
    }
  }

  inline void ComputedStyle::SetFillRule(css::computed::FillRule value) noexcept
  {
    if (value != FillStrokeInheritedData().FillRule)
    {
      MutableFillStrokeInheritedData().FillRule = value;
    }
  }

  inline void ComputedStyle::SetFilter(css::computed::Filter value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().Filter)
    {
      MutableFilterEffectsNonInheritedData().Filter = krys::move(value);
    }
  }

  inline void ComputedStyle::SetFitTolerance(css::computed::FitTolerance value) noexcept
  {
    if (value != GridNonInheritedData().FitTolerance)
    {
      MutableGridNonInheritedData().FitTolerance = krys::move(value);
    }
  }

  inline void ComputedStyle::SetFlexBasis(css::computed::FlexBasis value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexBasis)
    {
      MutableFlexboxNonInheritedData().FlexBasis = krys::move(value);
    }
  }

  inline void ComputedStyle::SetFlexDirection(css::computed::FlexDirection value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexDirection)
    {
      MutableFlexboxNonInheritedData().FlexDirection = value;
    }
  }

  inline void ComputedStyle::SetFlexGrow(css::computed::FlexGrow value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexGrow)
    {
      MutableFlexboxNonInheritedData().FlexGrow = value;
    }
  }

  inline void ComputedStyle::SetFlexShrink(css::computed::FlexShrink value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexShrink)
    {
      MutableFlexboxNonInheritedData().FlexShrink = value;
    }
  }

  inline void ComputedStyle::SetFlexWrap(css::computed::FlexWrap value) noexcept
  {
    if (value != FlexboxNonInheritedData().FlexWrap)
    {
      MutableFlexboxNonInheritedData().FlexWrap = value;
    }
  }

  inline void ComputedStyle::SetFloating(css::computed::Float value) noexcept
  {
    if (value != CSS2NonInheritedData().Floating)
    {
      MutableCSS2NonInheritedData().Floating = value;
    }
  }

  inline void ComputedStyle::SetFloodColor(css::computed::Color value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().FloodColor)
    {
      MutableFilterEffectsNonInheritedData().FloodColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetFloodOpacity(css::computed::Opacity value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().FloodOpacity)
    {
      MutableFilterEffectsNonInheritedData().FloodOpacity = value;
    }
  }

  inline void ComputedStyle::SetGridAutoColumns(css::computed::GridTrackSizes value) noexcept
  {
    if (value != GridNonInheritedData().GridAutoColumns)
    {
      MutableGridNonInheritedData().GridAutoColumns = krys::move(value);
    }
  }

  inline void ComputedStyle::SetGridAutoFlow(css::computed::GridAutoFlow value) noexcept
  {
    if (value != GridNonInheritedData().GridAutoFlow)
    {
      MutableGridNonInheritedData().GridAutoFlow = value;
    }
  }

  inline void ComputedStyle::SetGridAutoRows(css::computed::GridTrackSizes value) noexcept
  {
    if (value != GridNonInheritedData().GridAutoRows)
    {
      MutableGridNonInheritedData().GridAutoRows = krys::move(value);
    }
  }

  inline void ComputedStyle::SetGridItemColumnEnd(css::computed::GridPosition value) noexcept
  {
    if (value != GridNonInheritedData().GridItemColumnEnd)
    {
      MutableGridNonInheritedData().GridItemColumnEnd = krys::move(value);
    }
  }

  inline void ComputedStyle::SetGridItemColumnStart(css::computed::GridPosition value) noexcept
  {
    if (value != GridNonInheritedData().GridItemColumnStart)
    {
      MutableGridNonInheritedData().GridItemColumnStart = krys::move(value);
    }
  }

  inline void ComputedStyle::SetGridItemRowEnd(css::computed::GridPosition value) noexcept
  {
    if (value != GridNonInheritedData().GridItemRowEnd)
    {
      MutableGridNonInheritedData().GridItemRowEnd = krys::move(value);
    }
  }

  inline void ComputedStyle::SetGridItemRowStart(css::computed::GridPosition value) noexcept
  {
    if (value != GridNonInheritedData().GridItemRowStart)
    {
      MutableGridNonInheritedData().GridItemRowStart = krys::move(value);
    }
  }

  inline void ComputedStyle::SetGridTemplateAreas(css::computed::GridTemplateAreas value) noexcept
  {
    if (value != GridNonInheritedData().GridTemplateAreas)
    {
      MutableGridNonInheritedData().GridTemplateAreas = krys::move(value);
    }
  }

  inline void ComputedStyle::SetGridTemplateColumns(css::computed::GridTemplateList value) noexcept
  {
    if (value != GridNonInheritedData().GridTemplateColumns)
    {
      MutableGridNonInheritedData().GridTemplateColumns = krys::move(value);
    }
  }

  inline void ComputedStyle::SetGridTemplateRows(css::computed::GridTemplateList value) noexcept
  {
    if (value != GridNonInheritedData().GridTemplateRows)
    {
      MutableGridNonInheritedData().GridTemplateRows = krys::move(value);
    }
  }

  inline void ComputedStyle::SetHangingPunctuation(css::computed::HangingPunctuation value) noexcept
  {
    if (value != TextInheritedData().HangingPunctuation)
    {
      MutableTextInheritedData().HangingPunctuation = value;
    }
  }

  inline void ComputedStyle::SetHyphenateCharacter(css::computed::HyphenateCharacter value) noexcept
  {
    if (value != TextInheritedData().HyphenateCharacter)
    {
      MutableTextInheritedData().HyphenateCharacter = krys::move(value);
    }
  }

  inline void ComputedStyle::SetHyphenateLimitChars(css::computed::HyphenateLimitChars value) noexcept
  {
    if (value != TextInheritedData().HyphenateLimitChars)
    {
      MutableTextInheritedData().HyphenateLimitChars = value;
    }
  }

  inline void ComputedStyle::SetHyphenateLimitLines(css::computed::HyphenateLimitLines value) noexcept
  {
    if (value != TextInheritedData().HyphenateLimitLines)
    {
      MutableTextInheritedData().HyphenateLimitLines = value;
    }
  }

  inline void ComputedStyle::SetHyphens(css::computed::Hyphens value) noexcept
  {
    if (value != TextInheritedData().Hyphens)
    {
      MutableTextInheritedData().Hyphens = value;
    }
  }

  inline void ComputedStyle::SetImageOrientation(css::computed::ImageOrientation value) noexcept
  {
    if (value != ImagesInheritedData().ImageOrientation)
    {
      MutableImagesInheritedData().ImageOrientation = value;
    }
  }

  inline void ComputedStyle::SetImageRendering(css::computed::ImageRendering value) noexcept
  {
    if (value != ImagesInheritedData().ImageRendering)
    {
      MutableImagesInheritedData().ImageRendering = value;
    }
  }

  inline void ComputedStyle::SetInitialLetter(css::computed::InitialLetter value) noexcept
  {
    if (value != InlineNonInheritedData().InitialLetter)
    {
      MutableInlineNonInheritedData().InitialLetter = krys::move(value);
    }
  }

  inline void ComputedStyle::SetInputSecurity(css::computed::InputSecurity value) noexcept
  {
    if (value != FormsNonInheritedData().InputSecurity)
    {
      MutableFormsNonInheritedData().InputSecurity = value;
    }
  }

  inline void ComputedStyle::SetIsolation(css::computed::Isolation value) noexcept
  {
    if (value != CompositingNonInheritedData().Isolation)
    {
      MutableCompositingNonInheritedData().Isolation = value;
    }
  }

  inline void ComputedStyle::SetJustifyContent(css::computed::JustifyContent value) noexcept
  {
    if (value != AlignNonInheritedData().JustifyContent)
    {
      MutableAlignNonInheritedData().JustifyContent = value;
    }
  }

  inline void ComputedStyle::SetJustifyItems(css::computed::JustifyItems value) noexcept
  {
    if (value != AlignNonInheritedData().JustifyItems)
    {
      MutableAlignNonInheritedData().JustifyItems = value;
    }
  }

  inline void ComputedStyle::SetJustifySelf(css::computed::JustifySelf value) noexcept
  {
    if (value != AlignNonInheritedData().JustifySelf)
    {
      MutableAlignNonInheritedData().JustifySelf = value;
    }
  }

  inline void ComputedStyle::SetLightingColor(css::computed::Color value) noexcept
  {
    if (value != FilterEffectsNonInheritedData().LightingColor)
    {
      MutableFilterEffectsNonInheritedData().LightingColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetLineBreak(css::computed::LineBreak value) noexcept
  {
    if (value != TextInheritedData().LineBreak)
    {
      MutableTextInheritedData().LineBreak = value;
    }
  }

  inline void ComputedStyle::SetLineFitEdge(css::computed::LineFitEdge value) noexcept
  {
    if (value != InlineInheritedData().LineFitEdge)
    {
      MutableInlineInheritedData().LineFitEdge = value;
    }
  }

  inline void ComputedStyle::SetLineHeight(css::computed::LineHeight value) noexcept
  {
    if (value != InlineInheritedData().LineHeight)
    {
      MutableInlineInheritedData().LineHeight = krys::move(value);
    }
  }

  inline void ComputedStyle::SetListStyleImage(css::computed::ImageOrNone value) noexcept
  {
    if (value != ListsInheritedData().ListStyleImage)
    {
      MutableListsInheritedData().ListStyleImage = krys::move(value);
    }
  }

  inline void ComputedStyle::SetListStylePosition(css::computed::ListStylePosition value) noexcept
  {
    if (value != ListsInheritedData().ListStylePosition)
    {
      MutableListsInheritedData().ListStylePosition = value;
    }
  }

  inline void ComputedStyle::SetListStyleType(css::computed::ListStyleType value) noexcept
  {
    if (value != ListsInheritedData().ListStyleType)
    {
      MutableListsInheritedData().ListStyleType = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMarginTrim(css::computed::MarginTrim value) noexcept
  {
    if (value != BoxNonInheritedData().MarginTrim)
    {
      MutableBoxNonInheritedData().MarginTrim = value;
    }
  }

  inline void ComputedStyle::SetMarkerEnd(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != SVGInheritedData().MarkerEnd)
    {
      MutableSVGInheritedData().MarkerEnd = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMarkerMid(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != SVGInheritedData().MarkerMid)
    {
      MutableSVGInheritedData().MarkerMid = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMarkerStart(css::computed::SVGMarkerResource value) noexcept
  {
    if (value != SVGInheritedData().MarkerStart)
    {
      MutableSVGInheritedData().MarkerStart = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMaskBorderOutset(css::computed::MaskBorderOutset value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Outset)
    {
      MutableMaskingNonInheritedData().MaskBorder.Outset = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMaskBorderRepeat(css::computed::MaskBorderRepeat value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Repeat)
    {
      MutableMaskingNonInheritedData().MaskBorder.Repeat = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMaskBorderSlice(css::computed::MaskBorderSlice value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Slice)
    {
      MutableMaskingNonInheritedData().MaskBorder.Slice = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMaskBorderSource(css::computed::MaskBorderSource value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Source)
    {
      MutableMaskingNonInheritedData().MaskBorder.Source = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMaskBorderWidth(css::computed::MaskBorderWidth value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskBorder.Width)
    {
      MutableMaskingNonInheritedData().MaskBorder.Width = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMaskType(css::computed::MaskType value) noexcept
  {
    if (value != MaskingNonInheritedData().MaskType)
    {
      MutableMaskingNonInheritedData().MaskType = value;
    }
  }

  inline void ComputedStyle::SetMathShift(css::computed::MathShift value) noexcept
  {
    if (value != MathMLInheritedData().MathShift)
    {
      MutableMathMLInheritedData().MathShift = value;
    }
  }

  inline void ComputedStyle::SetMathStyle(css::computed::MathStyle value) noexcept
  {
    if (value != MathMLInheritedData().MathStyle)
    {
      MutableMathMLInheritedData().MathStyle = value;
    }
  }

  inline void ComputedStyle::SetMaxLines(css::computed::MaxLines value) noexcept
  {
    if (value != OverflowNonInheritedData().MaxLines)
    {
      MutableOverflowNonInheritedData().MaxLines = value;
    }
  }

  inline void ComputedStyle::SetObjectFit(css::computed::ObjectFit value) noexcept
  {
    if (value != ImagesNonInheritedData().ObjectFit)
    {
      MutableImagesNonInheritedData().ObjectFit = value;
    }
  }

  inline void ComputedStyle::SetObjectPosition(css::computed::ObjectPosition value) noexcept
  {
    if (value != ImagesNonInheritedData().ObjectPosition)
    {
      MutableImagesNonInheritedData().ObjectPosition = krys::move(value);
    }
  }

  inline void ComputedStyle::SetOffsetAnchor(css::computed::OffsetAnchor value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetAnchor)
    {
      MutableMotionNonInheritedData().OffsetAnchor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetOffsetDistance(css::computed::OffsetDistance value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetDistance)
    {
      MutableMotionNonInheritedData().OffsetDistance = krys::move(value);
    }
  }

  inline void ComputedStyle::SetOffsetPath(css::computed::OffsetPath value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetPath)
    {
      MutableMotionNonInheritedData().OffsetPath = krys::move(value);
    }
  }

  inline void ComputedStyle::SetOffsetPosition(css::computed::OffsetPosition value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetPosition)
    {
      MutableMotionNonInheritedData().OffsetPosition = krys::move(value);
    }
  }

  inline void ComputedStyle::SetOffsetRotate(css::computed::OffsetRotate value) noexcept
  {
    if (value != MotionNonInheritedData().OffsetRotate)
    {
      MutableMotionNonInheritedData().OffsetRotate = krys::move(value);
    }
  }

  inline void ComputedStyle::SetOpacity(css::computed::Opacity value) noexcept
  {
    if (value != ColorNonInheritedData().Opacity)
    {
      MutableColorNonInheritedData().Opacity = value;
    }
  }

  inline void ComputedStyle::SetOrder(css::computed::Order value) noexcept
  {
    if (value != DisplayNonInheritedData().Order)
    {
      MutableDisplayNonInheritedData().Order = value;
    }
  }

  inline void ComputedStyle::SetOrphans(css::computed::Orphans value) noexcept
  {
    if (value != BreakInheritedData().Orphans)
    {
      MutableBreakInheritedData().Orphans = value;
    }
  }

  inline void ComputedStyle::SetOutlineColor(css::computed::Color value) noexcept
  {
    if (value != UINonInheritedData().OutlineColor)
    {
      MutableUINonInheritedData().OutlineColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetOutlineOffset(css::computed::Length<> value) noexcept
  {
    if (value != UINonInheritedData().OutlineOffset)
    {
      MutableUINonInheritedData().OutlineOffset = value;
    }
  }

  inline void ComputedStyle::SetOutlineStyle(css::computed::OutlineStyle value) noexcept
  {
    if (value != UINonInheritedData().OutlineStyle)
    {
      MutableUINonInheritedData().OutlineStyle = value;
    }
  }

  inline void ComputedStyle::SetOutlineWidth(css::computed::LineWidth value) noexcept
  {
    if (value != UINonInheritedData().OutlineWidth)
    {
      MutableUINonInheritedData().OutlineWidth = value;
    }
  }

  inline void ComputedStyle::SetOverflowAnchor(css::computed::OverflowAnchor value) noexcept
  {
    if (value != ScrollAnchoringNonInheritedData().OverflowAnchor)
    {
      MutableScrollAnchoringNonInheritedData().OverflowAnchor = value;
    }
  }

  inline void ComputedStyle::SetOverflowWrap(css::computed::OverflowWrap value) noexcept
  {
    if (value != TextInheritedData().OverflowWrap)
    {
      MutableTextInheritedData().OverflowWrap = value;
    }
  }

  inline void ComputedStyle::SetOverlay(css::computed::Overlay value) noexcept
  {
    if (value != PositionNonInheritedData().Overlay)
    {
      MutablePositionNonInheritedData().Overlay = value;
    }
  }

  inline void ComputedStyle::SetPaintOrder(css::computed::PaintOrder value) noexcept
  {
    if (value != SVGInheritedData().PaintOrder)
    {
      MutableSVGInheritedData().PaintOrder = value;
    }
  }

  inline void ComputedStyle::SetPerspective(css::computed::Perspective value) noexcept
  {
    if (value != TransformsNonInheritedData().Perspective)
    {
      MutableTransformsNonInheritedData().Perspective = krys::move(value);
    }
  }

  inline void ComputedStyle::SetPerspectiveOrigin(css::computed::PerspectiveOrigin value) noexcept
  {
    if (value != TransformsNonInheritedData().PerspectiveOrigin)
    {
      MutableTransformsNonInheritedData().PerspectiveOrigin = krys::move(value);
    }
  }

  inline void ComputedStyle::SetPointerEvents(css::computed::PointerEvents value) noexcept
  {
    if (value != UIInheritedData().PointerEvents)
    {
      MutableUIInheritedData().PointerEvents = value;
    }
  }

  inline void ComputedStyle::SetPosition(css::computed::PositionType value) noexcept
  {
    if (value != PositionNonInheritedData().Position)
    {
      MutablePositionNonInheritedData().Position = value;
    }
  }

  inline void ComputedStyle::SetPositionAnchor(css::computed::PositionAnchor value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionAnchor)
    {
      MutableAnchorPositionNonInheritedData().PositionAnchor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetPositionArea(css::computed::PositionArea value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionArea)
    {
      MutableAnchorPositionNonInheritedData().PositionArea = value;
    }
  }

  inline void ComputedStyle::SetPositionTryFallbacks(css::computed::PositionTryFallbacks value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionTryFallbacks)
    {
      MutableAnchorPositionNonInheritedData().PositionTryFallbacks = krys::move(value);
    }
  }

  inline void ComputedStyle::SetPositionTryOrder(css::computed::PositionTryOrder value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionTryOrder)
    {
      MutableAnchorPositionNonInheritedData().PositionTryOrder = value;
    }
  }

  inline void ComputedStyle::SetPositionVisibility(css::computed::PositionVisibility value) noexcept
  {
    if (value != AnchorPositionNonInheritedData().PositionVisibility)
    {
      MutableAnchorPositionNonInheritedData().PositionVisibility = value;
    }
  }

  inline void ComputedStyle::SetPrintColorAdjust(css::computed::PrintColorAdjust value) noexcept
  {
    if (value != ColorAdjustInheritedData().PrintColorAdjust)
    {
      MutableColorAdjustInheritedData().PrintColorAdjust = value;
    }
  }

  inline void ComputedStyle::SetQuotes(css::computed::Quotes value) noexcept
  {
    if (value != ContentInheritedData().Quotes)
    {
      MutableContentInheritedData().Quotes = krys::move(value);
    }
  }

  inline void ComputedStyle::SetR(css::computed::SVGRadius value) noexcept
  {
    if (value != SVGNonInheritedData().R)
    {
      MutableSVGNonInheritedData().R = krys::move(value);
    }
  }

  inline void ComputedStyle::SetResize(css::computed::Resize value) noexcept
  {
    if (value != UINonInheritedData().Resize)
    {
      MutableUINonInheritedData().Resize = value;
    }
  }

  inline void ComputedStyle::SetRotate(css::computed::Rotate value) noexcept
  {
    if (value != TransformsNonInheritedData().Rotate)
    {
      MutableTransformsNonInheritedData().Rotate = krys::move(value);
    }
  }

  inline void ComputedStyle::SetRowGap(css::computed::GapGutter value) noexcept
  {
    if (value != GapsNonInheritedData().RowGap)
    {
      MutableGapsNonInheritedData().RowGap = krys::move(value);
    }
  }

  inline void ComputedStyle::SetRubyAlign(css::computed::RubyAlign value) noexcept
  {
    if (value != RubyInheritedData().RubyAlign)
    {
      MutableRubyInheritedData().RubyAlign = value;
    }
  }

  inline void ComputedStyle::SetRubyOverhang(css::computed::RubyOverhang value) noexcept
  {
    if (value != RubyInheritedData().RubyOverhang)
    {
      MutableRubyInheritedData().RubyOverhang = value;
    }
  }

  inline void ComputedStyle::SetRx(css::computed::SVGRadiusComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Rx)
    {
      MutableSVGNonInheritedData().Rx = krys::move(value);
    }
  }

  inline void ComputedStyle::SetRy(css::computed::SVGRadiusComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Ry)
    {
      MutableSVGNonInheritedData().Ry = krys::move(value);
    }
  }

  inline void ComputedStyle::SetScale(css::computed::Scale value) noexcept
  {
    if (value != TransformsNonInheritedData().Scale)
    {
      MutableTransformsNonInheritedData().Scale = krys::move(value);
    }
  }

  inline void ComputedStyle::SetScrollBehavior(css::computed::ScrollBehavior value) noexcept
  {
    if (value != OverflowNonInheritedData().ScrollBehavior)
    {
      MutableOverflowNonInheritedData().ScrollBehavior = value;
    }
  }

  inline void ComputedStyle::SetScrollSnapAlign(css::computed::ScrollSnapAlign value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollSnapAlign)
    {
      MutableScrollSnapNonInheritedData().ScrollSnapAlign = krys::move(value);
    }
  }

  inline void ComputedStyle::SetScrollSnapStop(css::computed::ScrollSnapStop value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollSnapStop)
    {
      MutableScrollSnapNonInheritedData().ScrollSnapStop = value;
    }
  }

  inline void ComputedStyle::SetScrollSnapType(css::computed::ScrollSnapType value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollSnapType)
    {
      MutableScrollSnapNonInheritedData().ScrollSnapType = krys::move(value);
    }
  }

  inline void ComputedStyle::SetScrollTimelineAxes(css::computed::ProgressTimelineAxes value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ScrollTimelineAxes)
    {
      MutableScrollAnimationsNonInheritedData().ScrollTimelineAxes = krys::move(value);
    }
  }

  inline void ComputedStyle::SetScrollTimelineNames(css::computed::ProgressTimelineNames value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ScrollTimelineNames)
    {
      MutableScrollAnimationsNonInheritedData().ScrollTimelineNames = krys::move(value);
    }
  }

  inline void ComputedStyle::SetScrollbarColor(css::computed::ScrollbarColor value) noexcept
  {
    if (value != ScrollbarsInheritedData().ScrollbarColor)
    {
      MutableScrollbarsInheritedData().ScrollbarColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetScrollbarGutter(css::computed::ScrollbarGutter value) noexcept
  {
    if (value != OverflowNonInheritedData().ScrollbarGutter)
    {
      MutableOverflowNonInheritedData().ScrollbarGutter = krys::move(value);
    }
  }

  inline void ComputedStyle::SetScrollbarWidth(css::computed::ScrollbarWidth value) noexcept
  {
    if (value != ScrollbarsNonInheritedData().ScrollbarWidth)
    {
      MutableScrollbarsNonInheritedData().ScrollbarWidth = value;
    }
  }

  inline void ComputedStyle::SetShapeImageThreshold(css::computed::ShapeImageThreshold value) noexcept
  {
    if (value != ShapesNonInheritedData().ShapeImageThreshold)
    {
      MutableShapesNonInheritedData().ShapeImageThreshold = value;
    }
  }

  inline void ComputedStyle::SetShapeMargin(css::computed::ShapeMargin value) noexcept
  {
    if (value != ShapesNonInheritedData().ShapeMargin)
    {
      MutableShapesNonInheritedData().ShapeMargin = krys::move(value);
    }
  }

  inline void ComputedStyle::SetShapeOutside(css::computed::ShapeOutside value) noexcept
  {
    if (value != ShapesNonInheritedData().ShapeOutside)
    {
      MutableShapesNonInheritedData().ShapeOutside = krys::move(value);
    }
  }

  inline void ComputedStyle::SetShapeRendering(css::computed::ShapeRendering value) noexcept
  {
    if (value != SVGInheritedData().ShapeRendering)
    {
      MutableSVGInheritedData().ShapeRendering = value;
    }
  }

  inline void ComputedStyle::SetSpeakAs(css::computed::SpeakAs value) noexcept
  {
    if (value != SpeechInheritedData().SpeakAs)
    {
      MutableSpeechInheritedData().SpeakAs = value;
    }
  }

  inline void ComputedStyle::SetStopColor(css::computed::Color value) noexcept
  {
    if (value != SVGNonInheritedData().StopColor)
    {
      MutableSVGNonInheritedData().StopColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetStopOpacity(css::computed::Opacity value) noexcept
  {
    if (value != SVGNonInheritedData().StopOpacity)
    {
      MutableSVGNonInheritedData().StopOpacity = value;
    }
  }

  inline void ComputedStyle::SetStroke(css::computed::SVGPaint value) noexcept
  {
    if (value != FillStrokeInheritedData().Stroke)
    {
      MutableFillStrokeInheritedData().Stroke = krys::move(value);
    }
  }

  inline void ComputedStyle::SetStrokeColor(css::computed::Color value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeColor)
    {
      MutableFillStrokeInheritedData().StrokeColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetStrokeColor(bool value) noexcept
  {
    if (value != _inheritedData->HasExplicitlySetStrokeColor)
    {
      _inheritedData.Access().HasExplicitlySetStrokeColor = value;
    }
  }

  inline void ComputedStyle::SetStrokeDashArray(css::computed::StrokeDasharray value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeDashArray)
    {
      MutableFillStrokeInheritedData().StrokeDashArray = krys::move(value);
    }
  }

  inline void ComputedStyle::SetStrokeDashOffset(css::computed::StrokeDashoffset value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeDashOffset)
    {
      MutableFillStrokeInheritedData().StrokeDashOffset = krys::move(value);
    }
  }

  inline void ComputedStyle::SetStrokeLinecap(css::computed::StrokeLinecap value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeLinecap)
    {
      MutableFillStrokeInheritedData().StrokeLinecap = value;
    }
  }

  inline void ComputedStyle::SetStrokeLinejoin(css::computed::StrokeLinejoin value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeLinejoin)
    {
      MutableFillStrokeInheritedData().StrokeLinejoin = value;
    }
  }

  inline void ComputedStyle::SetStrokeMiterLimit(css::computed::StrokeMiterlimit value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeMiterLimit)
    {
      MutableFillStrokeInheritedData().StrokeMiterLimit = value;
    }
  }

  inline void ComputedStyle::SetStrokeOpacity(css::computed::Opacity value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeOpacity)
    {
      MutableFillStrokeInheritedData().StrokeOpacity = value;
    }
  }

  inline void ComputedStyle::SetStrokeWidth(css::computed::StrokeWidth value) noexcept
  {
    if (value != FillStrokeInheritedData().StrokeWidth)
    {
      MutableFillStrokeInheritedData().StrokeWidth = krys::move(value);
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetStrokeWidth(bool value) noexcept
  {
    if (value != _inheritedData->HasExplicitlySetStrokeWidth)
    {
      _inheritedData.Access().HasExplicitlySetStrokeWidth = value;
    }
  }

  inline void ComputedStyle::SetTabSize(css::computed::TabSize value) noexcept
  {
    if (value != TextInheritedData().TabSize)
    {
      MutableTextInheritedData().TabSize = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTableLayout(css::computed::TableLayout value) noexcept
  {
    if (value != TablesNonInheritedData().TableLayout)
    {
      MutableTablesNonInheritedData().TableLayout = value;
    }
  }

  inline void ComputedStyle::SetTextAlign(css::computed::TextAlign value) noexcept
  {
    if (value != TextInheritedData().TextAlign)
    {
      MutableTextInheritedData().TextAlign = value;
    }
  }

  inline void ComputedStyle::SetTextAlignLast(css::computed::TextAlignLast value) noexcept
  {
    if (value != TextInheritedData().TextAlignLast)
    {
      MutableTextInheritedData().TextAlignLast = value;
    }
  }

  inline void ComputedStyle::SetTextAnchor(css::computed::TextAnchor value) noexcept
  {
    if (value != SVGInheritedData().TextAnchor)
    {
      MutableSVGInheritedData().TextAnchor = value;
    }
  }

  inline void ComputedStyle::SetTextBoxEdge(css::computed::TextBoxEdge value) noexcept
  {
    if (value != InlineInheritedData().TextBoxEdge)
    {
      MutableInlineInheritedData().TextBoxEdge = value;
    }
  }

  inline void ComputedStyle::SetTextBoxTrim(css::computed::TextBoxTrim value) noexcept
  {
    if (value != InlineNonInheritedData().TextBoxTrim)
    {
      MutableInlineNonInheritedData().TextBoxTrim = value;
    }
  }

  inline void ComputedStyle::SetTextCombine(css::computed::TextCombineUpright value) noexcept
  {
    if (value != WritingModesInheritedData().TextCombine)
    {
      MutableWritingModesInheritedData().TextCombine = value;
    }
  }

  inline void ComputedStyle::SetTextDecorationColor(css::computed::Color value) noexcept
  {
    if (value != TextDecorationNonInheritedData().TextDecorationColor)
    {
      MutableTextDecorationNonInheritedData().TextDecorationColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTextDecorationLine(css::computed::TextDecorationLine value) noexcept
  {
    if (value != TextDecorationNonInheritedData().TextDecorationLine)
    {
      MutableTextDecorationNonInheritedData().TextDecorationLine = value;
    }
  }

  inline void ComputedStyle::SetTextDecorationSkipInk(css::computed::TextDecorationSkipInk value) noexcept
  {
    if (value != TextDecorationInheritedData().TextDecorationSkipInk)
    {
      MutableTextDecorationInheritedData().TextDecorationSkipInk = value;
    }
  }

  inline void ComputedStyle::SetTextDecorationStyle(css::computed::TextDecorationStyle value) noexcept
  {
    if (value != TextDecorationNonInheritedData().TextDecorationStyle)
    {
      MutableTextDecorationNonInheritedData().TextDecorationStyle = value;
    }
  }

  inline void ComputedStyle::SetTextDecorationThickness(css::computed::TextDecorationThickness value) noexcept
  {
    if (value != TextDecorationNonInheritedData().TextDecorationThickness)
    {
      MutableTextDecorationNonInheritedData().TextDecorationThickness = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTextEmphasisColor(css::computed::Color value) noexcept
  {
    if (value != TextDecorationInheritedData().TextEmphasisColor)
    {
      MutableTextDecorationInheritedData().TextEmphasisColor = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTextEmphasisPosition(css::computed::TextEmphasisPosition value) noexcept
  {
    if (value != TextDecorationInheritedData().TextEmphasisPosition)
    {
      MutableTextDecorationInheritedData().TextEmphasisPosition = value;
    }
  }

  inline void ComputedStyle::SetTextEmphasisStyle(css::computed::TextEmphasisStyle value) noexcept
  {
    if (value != TextDecorationInheritedData().TextEmphasisStyle)
    {
      MutableTextDecorationInheritedData().TextEmphasisStyle = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTextGroupAlign(css::computed::TextGroupAlign value) noexcept
  {
    if (value != TextNonInheritedData().TextGroupAlign)
    {
      MutableTextNonInheritedData().TextGroupAlign = value;
    }
  }

  inline void ComputedStyle::SetTextIndent(css::computed::TextIndent value) noexcept
  {
    if (value != TextInheritedData().TextIndent)
    {
      MutableTextInheritedData().TextIndent = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTextJustify(css::computed::TextJustify value) noexcept
  {
    if (value != TextInheritedData().TextJustify)
    {
      MutableTextInheritedData().TextJustify = value;
    }
  }

  inline void ComputedStyle::SetTextOverflow(css::computed::TextOverflow value) noexcept
  {
    if (value != OverflowNonInheritedData().TextOverflow)
    {
      MutableOverflowNonInheritedData().TextOverflow = value;
    }
  }

  inline void ComputedStyle::SetTextShadow(css::computed::TextShadow value) noexcept
  {
    if (value != TextDecorationInheritedData().TextShadow)
    {
      MutableTextDecorationInheritedData().TextShadow = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTextTransform(css::computed::TextTransform value) noexcept
  {
    if (value != TextInheritedData().TextTransform)
    {
      MutableTextInheritedData().TextTransform = value;
    }
  }

  inline void ComputedStyle::SetTextUnderlineOffset(css::computed::TextUnderlineOffset value) noexcept
  {
    if (value != TextDecorationInheritedData().TextUnderlineOffset)
    {
      MutableTextDecorationInheritedData().TextUnderlineOffset = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTextUnderlinePosition(css::computed::TextUnderlinePosition value) noexcept
  {
    if (value != TextDecorationInheritedData().TextUnderlinePosition)
    {
      MutableTextDecorationInheritedData().TextUnderlinePosition = value;
    }
  }

  inline void ComputedStyle::SetTextWrapMode(css::computed::TextWrapMode value) noexcept
  {
    if (value != TextInheritedData().TextWrapMode)
    {
      MutableTextInheritedData().TextWrapMode = value;
    }
  }

  inline void ComputedStyle::SetTextWrapStyle(css::computed::TextWrapStyle value) noexcept
  {
    if (value != TextInheritedData().TextWrapStyle)
    {
      MutableTextInheritedData().TextWrapStyle = value;
    }
  }

  inline void ComputedStyle::SetTimelineScope(css::computed::NameScope value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().TimelineScope)
    {
      MutableScrollAnimationsNonInheritedData().TimelineScope = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTouchAction(css::computed::TouchAction value) noexcept
  {
    if (value != PointerEventsNonInheritedData().TouchAction)
    {
      MutablePointerEventsNonInheritedData().TouchAction = value;
    }
  }

  inline void ComputedStyle::SetTransform(css::computed::Transform value) noexcept
  {
    if (value != TransformsNonInheritedData().Transform)
    {
      MutableTransformsNonInheritedData().Transform = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTransformBox(css::computed::TransformBox value) noexcept
  {
    if (value != TransformsNonInheritedData().TransformBox)
    {
      MutableTransformsNonInheritedData().TransformBox = value;
    }
  }

  inline void ComputedStyle::SetTransformOrigin(css::computed::TransformOrigin value) noexcept
  {
    if (value != TransformsNonInheritedData().TransformOrigin)
    {
      MutableTransformsNonInheritedData().TransformOrigin = krys::move(value);
    }
  }

  inline void ComputedStyle::SetTransformStyle3D(css::computed::TransformStyle value) noexcept
  {
    if (value != TransformsNonInheritedData().TransformStyle3D)
    {
      MutableTransformsNonInheritedData().TransformStyle3D = value;
    }
  }

  inline void ComputedStyle::SetTranslate(css::computed::Translate value) noexcept
  {
    if (value != TransformsNonInheritedData().Translate)
    {
      MutableTransformsNonInheritedData().Translate = krys::move(value);
    }
  }

  inline void ComputedStyle::SetUnicodeBidi(css::computed::UnicodeBidi value) noexcept
  {
    if (value != WritingModesNonInheritedData().UnicodeBidi)
    {
      MutableWritingModesNonInheritedData().UnicodeBidi = value;
    }
  }

  inline void ComputedStyle::SetUserSelect(css::computed::UserSelect value) noexcept
  {
    if (value != UIInheritedData().UserSelect)
    {
      MutableUIInheritedData().UserSelect = value;
    }
  }

  inline void ComputedStyle::SetVectorEffect(css::computed::VectorEffect value) noexcept
  {
    if (value != SVGNonInheritedData().VectorEffect)
    {
      MutableSVGNonInheritedData().VectorEffect = value;
    }
  }

  inline void ComputedStyle::SetVerticalAlign(css::computed::VerticalAlign value) noexcept
  {
    if (value != InlineNonInheritedData().VerticalAlign)
    {
      MutableInlineNonInheritedData().VerticalAlign = krys::move(value);
    }
  }

  inline void ComputedStyle::SetViewTimelineAxes(css::computed::ProgressTimelineAxes value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ViewTimelineAxes)
    {
      MutableScrollAnimationsNonInheritedData().ViewTimelineAxes = krys::move(value);
    }
  }

  inline void ComputedStyle::SetViewTimelineInsets(css::computed::ViewTimelineInset value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ViewTimelineInsets)
    {
      MutableScrollAnimationsNonInheritedData().ViewTimelineInsets = krys::move(value);
    }
  }

  inline void ComputedStyle::SetViewTimelineNames(css::computed::ProgressTimelineNames value) noexcept
  {
    if (value != ScrollAnimationsNonInheritedData().ViewTimelineNames)
    {
      MutableScrollAnimationsNonInheritedData().ViewTimelineNames = krys::move(value);
    }
  }

  inline void ComputedStyle::SetVisibility(css::computed::Visibility value) noexcept
  {
    if (value != static_cast<css::computed::Visibility>(_inheritedFlags.Visibility))
    {
      _inheritedFlags.Visibility = ToUnderlying(value);
    }
  }

  inline void ComputedStyle::SetWhiteSpaceCollapse(css::computed::WhiteSpaceCollapse value) noexcept
  {
    if (value != TextInheritedData().WhiteSpaceCollapse)
    {
      MutableTextInheritedData().WhiteSpaceCollapse = value;
    }
  }

  inline void ComputedStyle::SetWidows(css::computed::Widows value) noexcept
  {
    if (value != BreakInheritedData().Widows)
    {
      MutableBreakInheritedData().Widows = value;
    }
  }

  inline void ComputedStyle::SetWillChange(css::computed::WillChange value) noexcept
  {
    if (value != WillChangeNonInheritedData().WillChange)
    {
      MutableWillChangeNonInheritedData().WillChange = krys::move(value);
    }
  }

  inline void ComputedStyle::SetWordBreak(css::computed::WordBreak value) noexcept
  {
    if (value != TextInheritedData().WordBreak)
    {
      MutableTextInheritedData().WordBreak = value;
    }
  }

  inline void ComputedStyle::SetX(css::computed::SVGCoordinateComponent value) noexcept
  {
    if (value != SVGNonInheritedData().X)
    {
      MutableSVGNonInheritedData().X = krys::move(value);
    }
  }

  inline void ComputedStyle::SetY(css::computed::SVGCoordinateComponent value) noexcept
  {
    if (value != SVGNonInheritedData().Y)
    {
      MutableSVGNonInheritedData().Y = krys::move(value);
    }
  }

  inline void ComputedStyle::SetSpecifiedZIndex(css::computed::ZIndex value) noexcept
  {
    if (value != CSS2NonInheritedData().SpecifiedZIndex)
    {
      MutableCSS2NonInheritedData().SpecifiedZIndex = value;
    }
  }

  inline void ComputedStyle::SetTextDecorationLineInEffect(css::computed::TextDecorationLine value) noexcept
  {
    if (value != UsedTextDecorationInheritedData().TextDecorationLineInEffect)
    {
      MutableUsedTextDecorationInheritedData().TextDecorationLineInEffect = value;
    }
  }

  inline void ComputedStyle::SetTextSecurity(css::computed::TextSecurity value) noexcept
  {
    if (value != TextInheritedData().TextSecurity)
    {
      MutableTextInheritedData().TextSecurity = value;
    }
  }

  inline void ComputedStyle::SetUserDrag(css::computed::UserDrag value) noexcept
  {
    if (value != UINonInheritedData().UserDrag)
    {
      MutableUINonInheritedData().UserDrag = value;
    }
  }

  inline void ComputedStyle::SetUserModify(css::computed::UserModify value) noexcept
  {
    if (value != UIInheritedData().UserModify)
    {
      MutableUIInheritedData().UserModify = value;
    }
  }

  inline void ComputedStyle::SetBorderBottomColor(css::computed::Color value) noexcept
  {
    if (value != BordersNonInheritedData().BorderBottom.Color)
    {
      MutableBordersNonInheritedData().BorderBottom.Color = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderBottomLeftRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRadii.BottomLeft())
    {
      MutableBordersNonInheritedData().BorderRadii.SetBottomLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetBorderBottomLeftRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetBorderBottomLeftRadius)
    {
      _nonInheritedData.Access().HasExplicitlySetBorderBottomLeftRadius = value;
    }
  }

  inline void ComputedStyle::SetBorderBottomRightRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRadii.BottomRight())
    {
      MutableBordersNonInheritedData().BorderRadii.SetBottomRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetBorderBottomRightRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetBorderBottomRightRadius)
    {
      _nonInheritedData.Access().HasExplicitlySetBorderBottomRightRadius = value;
    }
  }

  inline void ComputedStyle::SetBorderBottomStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != BordersNonInheritedData().BorderBottom.Style)
    {
      MutableBordersNonInheritedData().BorderBottom.Style = value;
    }
  }

  inline void ComputedStyle::SetBorderBottomWidth(css::computed::LineWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderBottom.Width)
    {
      MutableBordersNonInheritedData().BorderBottom.Width = value;
    }
  }

  inline void ComputedStyle::SetBorderLeftColor(css::computed::Color value) noexcept
  {
    if (value != BordersNonInheritedData().BorderLeft.Color)
    {
      MutableBordersNonInheritedData().BorderLeft.Color = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderLeftStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != BordersNonInheritedData().BorderLeft.Style)
    {
      MutableBordersNonInheritedData().BorderLeft.Style = value;
    }
  }

  inline void ComputedStyle::SetBorderLeftWidth(css::computed::LineWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderLeft.Width)
    {
      MutableBordersNonInheritedData().BorderLeft.Width = value;
    }
  }

  inline void ComputedStyle::SetBorderRightColor(css::computed::Color value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRight.Color)
    {
      MutableBordersNonInheritedData().BorderRight.Color = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderRightStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRight.Style)
    {
      MutableBordersNonInheritedData().BorderRight.Style = value;
    }
  }

  inline void ComputedStyle::SetBorderRightWidth(css::computed::LineWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRight.Width)
    {
      MutableBordersNonInheritedData().BorderRight.Width = value;
    }
  }

  inline void ComputedStyle::SetBorderTopColor(css::computed::Color value) noexcept
  {
    if (value != BordersNonInheritedData().BorderTop.Color)
    {
      MutableBordersNonInheritedData().BorderTop.Color = krys::move(value);
    }
  }

  inline void ComputedStyle::SetBorderTopLeftRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRadii.TopLeft())
    {
      MutableBordersNonInheritedData().BorderRadii.SetTopLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetBorderTopLeftRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetBorderTopLeftRadius)
    {
      _nonInheritedData.Access().HasExplicitlySetBorderTopLeftRadius = value;
    }
  }

  inline void ComputedStyle::SetBorderTopRightRadius(css::computed::BorderRadiusValue value) noexcept
  {
    if (value != BordersNonInheritedData().BorderRadii.TopRight())
    {
      MutableBordersNonInheritedData().BorderRadii.SetTopRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetHasExplicitlySetBorderTopRightRadius(bool value) noexcept
  {
    if (value != _nonInheritedData->HasExplicitlySetBorderTopRightRadius)
    {
      _nonInheritedData.Access().HasExplicitlySetBorderTopRightRadius = value;
    }
  }

  inline void ComputedStyle::SetBorderTopStyle(css::computed::BorderStyle value) noexcept
  {
    if (value != BordersNonInheritedData().BorderTop.Style)
    {
      MutableBordersNonInheritedData().BorderTop.Style = value;
    }
  }

  inline void ComputedStyle::SetBorderTopWidth(css::computed::LineWidth value) noexcept
  {
    if (value != BordersNonInheritedData().BorderTop.Width)
    {
      MutableBordersNonInheritedData().BorderTop.Width = value;
    }
  }

  inline void ComputedStyle::SetBottom(css::computed::InsetEdge value) noexcept
  {
    if (value != PositionNonInheritedData().Inset->Bottom())
    {
      MutablePositionNonInheritedData().Inset->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetContainIntrinsicHeight(css::computed::ContainIntrinsicSize value) noexcept
  {
    if (value != SizingNonInheritedData().ContainIntrinsicHeight)
    {
      MutableSizingNonInheritedData().ContainIntrinsicHeight = krys::move(value);
    }
  }

  inline void ComputedStyle::SetContainIntrinsicWidth(css::computed::ContainIntrinsicSize value) noexcept
  {
    if (value != SizingNonInheritedData().ContainIntrinsicWidth)
    {
      MutableSizingNonInheritedData().ContainIntrinsicWidth = krys::move(value);
    }
  }

  inline void ComputedStyle::SetCornerBottomLeftShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != BordersNonInheritedData().CornerShapes.BottomLeft())
    {
      MutableBordersNonInheritedData().CornerShapes.SetBottomLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetCornerBottomRightShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != BordersNonInheritedData().CornerShapes.BottomRight())
    {
      MutableBordersNonInheritedData().CornerShapes.SetBottomRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetCornerTopLeftShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != BordersNonInheritedData().CornerShapes.TopLeft())
    {
      MutableBordersNonInheritedData().CornerShapes.SetTopLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetCornerTopRightShape(css::computed::CornerShapeValue value) noexcept
  {
    if (value != BordersNonInheritedData().CornerShapes.TopRight())
    {
      MutableBordersNonInheritedData().CornerShapes.SetTopRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetHeight(css::computed::PreferredSize value) noexcept
  {
    if (value != SizingNonInheritedData().Height)
    {
      MutableSizingNonInheritedData().Height = krys::move(value);
    }
  }

  inline void ComputedStyle::SetLeft(css::computed::InsetEdge value) noexcept
  {
    if (value != PositionNonInheritedData().Inset->Left())
    {
      MutablePositionNonInheritedData().Inset->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMarginBottom(css::computed::MarginEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Margin->Bottom())
    {
      MutableBoxNonInheritedData().Margin->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMarginLeft(css::computed::MarginEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Margin->Left())
    {
      MutableBoxNonInheritedData().Margin->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMarginRight(css::computed::MarginEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Margin->Right())
    {
      MutableBoxNonInheritedData().Margin->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMarginTop(css::computed::MarginEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Margin->Top())
    {
      MutableBoxNonInheritedData().Margin->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMaxHeight(css::computed::MaximumSize value) noexcept
  {
    if (value != SizingNonInheritedData().MaxHeight)
    {
      MutableSizingNonInheritedData().MaxHeight = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMaxWidth(css::computed::MaximumSize value) noexcept
  {
    if (value != SizingNonInheritedData().MaxWidth)
    {
      MutableSizingNonInheritedData().MaxWidth = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMinHeight(css::computed::MinimumSize value) noexcept
  {
    if (value != SizingNonInheritedData().MinHeight)
    {
      MutableSizingNonInheritedData().MinHeight = krys::move(value);
    }
  }

  inline void ComputedStyle::SetMinWidth(css::computed::MinimumSize value) noexcept
  {
    if (value != SizingNonInheritedData().MinWidth)
    {
      MutableSizingNonInheritedData().MinWidth = krys::move(value);
    }
  }

  inline void ComputedStyle::SetOverflowX(css::computed::Overflow value) noexcept
  {
    if (value != OverflowNonInheritedData().OverflowX)
    {
      MutableOverflowNonInheritedData().OverflowX = value;
    }
  }

  inline void ComputedStyle::SetOverflowY(css::computed::Overflow value) noexcept
  {
    if (value != OverflowNonInheritedData().OverflowY)
    {
      MutableOverflowNonInheritedData().OverflowY = value;
    }
  }

  inline void ComputedStyle::SetOverscrollBehaviorX(css::computed::OverscrollBehavior value) noexcept
  {
    if (value != OverscrollNonInheritedData().OverscrollBehaviorX)
    {
      MutableOverscrollNonInheritedData().OverscrollBehaviorX = value;
    }
  }

  inline void ComputedStyle::SetOverscrollBehaviorY(css::computed::OverscrollBehavior value) noexcept
  {
    if (value != OverscrollNonInheritedData().OverscrollBehaviorY)
    {
      MutableOverscrollNonInheritedData().OverscrollBehaviorY = value;
    }
  }

  inline void ComputedStyle::SetPaddingBottom(css::computed::PaddingEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Padding->Bottom())
    {
      MutableBoxNonInheritedData().Padding->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetPaddingLeft(css::computed::PaddingEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Padding->Left())
    {
      MutableBoxNonInheritedData().Padding->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetPaddingRight(css::computed::PaddingEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Padding->Right())
    {
      MutableBoxNonInheritedData().Padding->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetPaddingTop(css::computed::PaddingEdge value) noexcept
  {
    if (value != BoxNonInheritedData().Padding->Top())
    {
      MutableBoxNonInheritedData().Padding->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetRight(css::computed::InsetEdge value) noexcept
  {
    if (value != PositionNonInheritedData().Inset->Right())
    {
      MutablePositionNonInheritedData().Inset->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetScrollMarginBottom(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollMargin->Bottom())
    {
      MutableScrollSnapNonInheritedData().ScrollMargin->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetScrollMarginLeft(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollMargin->Left())
    {
      MutableScrollSnapNonInheritedData().ScrollMargin->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetScrollMarginRight(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollMargin->Right())
    {
      MutableScrollSnapNonInheritedData().ScrollMargin->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetScrollMarginTop(css::computed::ScrollMarginEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollMargin->Top())
    {
      MutableScrollSnapNonInheritedData().ScrollMargin->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetScrollPaddingBottom(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollPadding->Bottom())
    {
      MutableScrollSnapNonInheritedData().ScrollPadding->SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetScrollPaddingLeft(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollPadding->Left())
    {
      MutableScrollSnapNonInheritedData().ScrollPadding->SetLeft(krys::move(value));
    }
  }

  inline void ComputedStyle::SetScrollPaddingRight(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollPadding->Right())
    {
      MutableScrollSnapNonInheritedData().ScrollPadding->SetRight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetScrollPaddingTop(css::computed::ScrollPaddingEdge value) noexcept
  {
    if (value != ScrollSnapNonInheritedData().ScrollPadding->Top())
    {
      MutableScrollSnapNonInheritedData().ScrollPadding->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetTop(css::computed::InsetEdge value) noexcept
  {
    if (value != PositionNonInheritedData().Inset->Top())
    {
      MutablePositionNonInheritedData().Inset->SetTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetWidth(css::computed::PreferredSize value) noexcept
  {
    if (value != SizingNonInheritedData().Width)
    {
      MutableSizingNonInheritedData().Width = krys::move(value);
    }
  }

  inline void ComputedStyle::SetLogicalWidth(css::computed::PreferredSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetWidth(krys::move(value));
    }
    else
    {
      SetHeight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetLogicalHeight(css::computed::PreferredSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetHeight(krys::move(value));
    }
    else
    {
      SetWidth(krys::move(value));
    }
  }

  inline void ComputedStyle::SetBorderWidthStart(css::computed::LineWidth value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetBorderLeftWidth(krys::move(value));
      }
      else
      {
        SetBorderRightWidth(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetBorderTopWidth(krys::move(value));
      }
      else
      {
        SetBorderBottomWidth(krys::move(value));
      }
    }
  }

  inline void ComputedStyle::SetBorderWidthEnd(css::computed::LineWidth value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetBorderRightWidth(krys::move(value));
      }
      else
      {
        SetBorderLeftWidth(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetBorderBottomWidth(krys::move(value));
      }
      else
      {
        SetBorderTopWidth(krys::move(value));
      }
    }
  }

  inline void ComputedStyle::SetBorderWidthBefore(css::computed::LineWidth value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetBorderLeftWidth(krys::move(value));
      case FlowDirection::RightToLeft: return SetBorderRightWidth(krys::move(value));
      case FlowDirection::TopToBottom: return SetBorderTopWidth(krys::move(value));
      case FlowDirection::BottomToTop: return SetBorderBottomWidth(krys::move(value));
    }
  }

  inline void ComputedStyle::SetBorderWidthAfter(css::computed::LineWidth value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetBorderRightWidth(krys::move(value));
      case FlowDirection::RightToLeft: return SetBorderLeftWidth(krys::move(value));
      case FlowDirection::TopToBottom: return SetBorderBottomWidth(krys::move(value));
      case FlowDirection::BottomToTop: return SetBorderTopWidth(krys::move(value));
    }
  }

  inline void ComputedStyle::SetBorderWidthLogicalLeft(css::computed::LineWidth value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetBorderLeftWidth(krys::move(value));
    }
    else
    {
      SetBorderTopWidth(krys::move(value));
    }
  }

  inline void ComputedStyle::SetBorderWidthLogicalRight(css::computed::LineWidth value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetBorderRightWidth(krys::move(value));
    }
    else
    {
      SetBorderBottomWidth(krys::move(value));
    }
  }

  inline void ComputedStyle::SetInsetStart(css::computed::InsetEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetLeft(krys::move(value));
      }
      else
      {
        SetRight(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetTop(krys::move(value));
      }
      else
      {
        SetBottom(krys::move(value));
      }
    }
  }

  inline void ComputedStyle::SetInsetEnd(css::computed::InsetEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetRight(krys::move(value));
      }
      else
      {
        SetLeft(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetBottom(krys::move(value));
      }
      else
      {
        SetTop(krys::move(value));
      }
    }
  }

  inline void ComputedStyle::SetInsetBefore(css::computed::InsetEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetLeft(krys::move(value));
      case FlowDirection::RightToLeft: return SetRight(krys::move(value));
      case FlowDirection::TopToBottom: return SetTop(krys::move(value));
      case FlowDirection::BottomToTop: return SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetInsetAfter(css::computed::InsetEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetRight(krys::move(value));
      case FlowDirection::RightToLeft: return SetLeft(krys::move(value));
      case FlowDirection::TopToBottom: return SetBottom(krys::move(value));
      case FlowDirection::BottomToTop: return SetTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetInsetLogicalLeft(css::computed::InsetEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetLeft(krys::move(value));
    }
    else
    {
      SetTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetInsetLogicalRight(css::computed::InsetEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetRight(krys::move(value));
    }
    else
    {
      SetBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMarginStart(css::computed::MarginEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetMarginLeft(krys::move(value));
      }
      else
      {
        SetMarginRight(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetMarginTop(krys::move(value));
      }
      else
      {
        SetMarginBottom(krys::move(value));
      }
    }
  }

  inline void ComputedStyle::SetMarginEnd(css::computed::MarginEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetMarginRight(krys::move(value));
      }
      else
      {
        SetMarginLeft(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetMarginBottom(krys::move(value));
      }
      else
      {
        SetMarginTop(krys::move(value));
      }
    }
  }

  inline void ComputedStyle::SetMarginBefore(css::computed::MarginEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetMarginLeft(krys::move(value));
      case FlowDirection::RightToLeft: return SetMarginRight(krys::move(value));
      case FlowDirection::TopToBottom: return SetMarginTop(krys::move(value));
      case FlowDirection::BottomToTop: return SetMarginBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMarginAfter(css::computed::MarginEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetMarginRight(krys::move(value));
      case FlowDirection::RightToLeft: return SetMarginLeft(krys::move(value));
      case FlowDirection::TopToBottom: return SetMarginBottom(krys::move(value));
      case FlowDirection::BottomToTop: return SetMarginTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMarginLogicalLeft(css::computed::MarginEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMarginLeft(krys::move(value));
    }
    else
    {
      SetMarginTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetMarginLogicalRight(css::computed::MarginEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMarginRight(krys::move(value));
    }
    else
    {
      SetMarginBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetLogicalMaxWidth(css::computed::MaximumSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMaxWidth(krys::move(value));
    }
    else
    {
      SetMaxHeight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetLogicalMaxHeight(css::computed::MaximumSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMaxHeight(krys::move(value));
    }
    else
    {
      SetMaxWidth(krys::move(value));
    }
  }

  inline void ComputedStyle::SetLogicalMinWidth(css::computed::MinimumSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMinWidth(krys::move(value));
    }
    else
    {
      SetMinHeight(krys::move(value));
    }
  }

  inline void ComputedStyle::SetLogicalMinHeight(css::computed::MinimumSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetMinHeight(krys::move(value));
    }
    else
    {
      SetMinWidth(krys::move(value));
    }
  }

  inline void ComputedStyle::SetPaddingStart(css::computed::PaddingEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetPaddingLeft(krys::move(value));
      }
      else
      {
        SetPaddingRight(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetPaddingTop(krys::move(value));
      }
      else
      {
        SetPaddingBottom(krys::move(value));
      }
    }
  }

  inline void ComputedStyle::SetPaddingEnd(css::computed::PaddingEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      if (GetWritingMode().IsInlineLeftToRight())
      {
        SetPaddingRight(krys::move(value));
      }
      else
      {
        SetPaddingLeft(krys::move(value));
      }
    }
    else
    {
      if (GetWritingMode().IsInlineTopToBottom())
      {
        SetPaddingBottom(krys::move(value));
      }
      else
      {
        SetPaddingTop(krys::move(value));
      }
    }
  }

  inline void ComputedStyle::SetPaddingBefore(css::computed::PaddingEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetPaddingLeft(krys::move(value));
      case FlowDirection::RightToLeft: return SetPaddingRight(krys::move(value));
      case FlowDirection::TopToBottom: return SetPaddingTop(krys::move(value));
      case FlowDirection::BottomToTop: return SetPaddingBottom(krys::move(value));
    }
  }

  inline void ComputedStyle::SetPaddingAfter(css::computed::PaddingEdge value) noexcept
  {
    switch (GetWritingMode().BlockDirection())
    {
      case FlowDirection::LeftToRight: return SetPaddingRight(krys::move(value));
      case FlowDirection::RightToLeft: return SetPaddingLeft(krys::move(value));
      case FlowDirection::TopToBottom: return SetPaddingBottom(krys::move(value));
      case FlowDirection::BottomToTop: return SetPaddingTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetPaddingLogicalLeft(css::computed::PaddingEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetPaddingLeft(krys::move(value));
    }
    else
    {
      SetPaddingTop(krys::move(value));
    }
  }

  inline void ComputedStyle::SetPaddingLogicalRight(css::computed::PaddingEdge value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetPaddingRight(krys::move(value));
    }
    else
    {
      SetPaddingBottom(krys::move(value));
    }
  }

  inline void
    ComputedStyle::SetLogicalContainIntrinsicWidth(css::computed::ContainIntrinsicSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetContainIntrinsicWidth(krys::move(value));
    }
    else
    {
      SetContainIntrinsicHeight(krys::move(value));
    }
  }

  inline void
    ComputedStyle::SetLogicalContainIntrinsicHeight(css::computed::ContainIntrinsicSize value) noexcept
  {
    if (GetWritingMode().IsHorizontal())
    {
      SetContainIntrinsicHeight(krys::move(value));
    }
    else
    {
      SetContainIntrinsicWidth(krys::move(value));
    }
  }

  inline void ComputedStyle::AddToTextDecorationLineInEffect(computed::TextDecorationLine line) noexcept
  {
    auto lines = TextDecorationLineInEffect();
    lines.AddOrReplaceIfNotNone(line);
    SetTextDecorationLineInEffect(lines);
  }

  inline void ComputedStyle::ContainIntrinsicWidthAddAuto() noexcept
  {
    SetContainIntrinsicWidth(ContainIntrinsicWidth().AddingAuto());
  }

  inline void ComputedStyle::ContainIntrinsicHeightAddAuto() noexcept
  {
    SetContainIntrinsicHeight(ContainIntrinsicHeight().AddingAuto());
  }

  inline void ComputedStyle::SetGridAutoFlowDirection(computed::GridAutoFlow::Direction direction) noexcept
  {
    if (GridNonInheritedData().GridAutoFlow.GetDirection() != direction)
    {
      MutableGridNonInheritedData().GridAutoFlow.SetDirection(direction);
    }
  }
}
