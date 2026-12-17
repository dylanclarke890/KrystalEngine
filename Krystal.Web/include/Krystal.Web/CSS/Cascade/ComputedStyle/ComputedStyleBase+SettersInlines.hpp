#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementType.hpp"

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

  inline void ComputedStyleBase::SetIsLink(bool isLink) noexcept
  {
    _nonInheritedFlags.IsLink = isLink;
  }

  inline void ComputedStyleBase::SetEmptyState(bool emptyState) noexcept
  {
    _nonInheritedFlags.EmptyState = emptyState;
  }

  inline void ComputedStyleBase::SetFirstChildState() noexcept
  {
    _nonInheritedFlags.FirstChildState = true;
  }

  inline void ComputedStyleBase::SetLastChildState() noexcept
  {
    _nonInheritedFlags.LastChildState = true;
  }

#pragma endregion

#pragma region What the style depends on

  // Each of these is only ever turned on, by the cascade, so they're written without first reading them.

  inline void ComputedStyleBase::SetUsesViewportUnits() noexcept
  {
    _nonInheritedFlags.UsesViewportUnits = true;
  }

  inline void ComputedStyleBase::SetUsesContainerUnits() noexcept
  {
    _nonInheritedFlags.UsesContainerUnits = true;
  }

  inline void ComputedStyleBase::SetUsesTreeCountingFunctions() noexcept
  {
    _nonInheritedFlags.UsesTreeCountingFunctions = true;
  }

  inline void ComputedStyleBase::SetHasExplicitlyInheritedProperties() noexcept
  {
    _nonInheritedFlags.HasExplicitlyInheritedProperties = true;
  }

  inline void ComputedStyleBase::SetDisallowsInheritanceFastPath() noexcept
  {
    _nonInheritedFlags.DisallowsInheritanceFastPath = true;
  }

  // The rest are in shared groups, which are only copied to write a value they don't have yet.

  inline void ComputedStyleBase::SetUsesAnchorFunctions() noexcept
  {
    if (!_nonInheritedData->RareData->UsesAnchorFunctions)
    {
      _nonInheritedData.Access().RareData.Access().UsesAnchorFunctions = true;
    }
  }

  inline void ComputedStyleBase::SetAnchorFunctionScrollCompensatedAxes(EnumSet<BoxAxis> axes) noexcept
  {
    if (_nonInheritedData->RareData->AnchorFunctionScrollCompensatedAxes != axes.ToRaw())
    {
      _nonInheritedData.Access().RareData.Access().AnchorFunctionScrollCompensatedAxes = axes.ToRaw();
    }
  }

  inline void ComputedStyleBase::SetHasDisplayAffectedByAnimations() noexcept
  {
    if (!_nonInheritedData->RareData->HasDisplayAffectedByAnimations)
    {
      _nonInheritedData.Access().RareData.Access().HasDisplayAffectedByAnimations = true;
    }
  }

  inline void ComputedStyleBase::SetHasAttrContent() noexcept
  {
    if (!_nonInheritedData->RareData->HasAttrContent)
    {
      _nonInheritedData.Access().RareData.Access().HasAttrContent = true;
    }
  }

#pragma endregion

#pragma region Used values

  inline void ComputedStyleBase::SetEffectiveDisplay(computed::Display display) noexcept
  {
    if (DisplayNonInheritedData().EffectiveDisplay != display)
    {
      MutableDisplayNonInheritedData().EffectiveDisplay = display;
    }
  }

  inline void ComputedStyleBase::SetUsedAppearance(computed::Appearance appearance) noexcept
  {
    if (UsedUINonInheritedData().Appearance != appearance)
    {
      MutableUsedUINonInheritedData().Appearance = appearance;
    }
  }

  inline void
    ComputedStyleBase::SetUsedContentVisibility(computed::ContentVisibility contentVisibility) noexcept
  {
    if (UsedContainInheritedData().ContentVisibility != contentVisibility)
    {
      MutableUsedContainInheritedData().ContentVisibility = contentVisibility;
    }
  }

  inline void ComputedStyleBase::SetUsedTouchAction(computed::TouchAction touchAction) noexcept
  {
    if (UsedPointerEventsInheritedData().TouchAction != touchAction)
    {
      MutableUsedPointerEventsInheritedData().TouchAction = touchAction;
    }
  }

  inline void ComputedStyleBase::SetUsedZIndex(computed::ZIndex zIndex) noexcept
  {
    if (UsedCSS2NonInheritedData().ZIndex != zIndex)
    {
      MutableUsedCSS2NonInheritedData().ZIndex = zIndex;
    }
  }

  inline void ComputedStyleBase::SetEffectiveInert(bool inert) noexcept
  {
    if (_rareInheritedData->EffectiveInert != inert)
    {
      _rareInheritedData.Access().EffectiveInert = inert;
    }
  }

  inline void ComputedStyleBase::SetIsEffectivelyTransparent(bool transparent) noexcept
  {
    if (_rareInheritedData->EffectivelyTransparent != transparent)
    {
      _rareInheritedData.Access().EffectivelyTransparent = transparent;
    }
  }

  inline void ComputedStyleBase::SetIsForceHidden() noexcept
  {
    if (!_rareInheritedData->IsForceHidden)
    {
      _rareInheritedData.Access().IsForceHidden = true;
    }
  }

  inline void ComputedStyleBase::SetAutoRevealsWhenFound() noexcept
  {
    if (!_rareInheritedData->AutoRevealsWhenFound)
    {
      _rareInheritedData.Access().AutoRevealsWhenFound = true;
    }
  }

  inline void ComputedStyleBase::SetInsideSubmitButton(bool inside) noexcept
  {
    if (_rareInheritedData->InsideSubmitButton != inside)
    {
      _rareInheritedData.Access().InsideSubmitButton = inside;
    }
  }

  inline void ComputedStyleBase::SetLineBoxSizing(web::LineBoxSizing sizing) noexcept
  {
    if (_rareInheritedData->LineBoxSizing != ToUnderlying(sizing))
    {
      _rareInheritedData.Access().LineBoxSizing = ToUnderlying(sizing);
    }
  }

  inline void ComputedStyleBase::SetUsedPositionOptionIndex(Maybe<size_t> index) noexcept
  {
    if (UsedAnchorPositionNonInheritedData().PositionOptionIndex != index)
    {
      MutableUsedAnchorPositionNonInheritedData().PositionOptionIndex = index;
    }
  }

  inline void ComputedStyleBase::SetTransformStyleForcedToFlat(bool flat) noexcept
  {
    if (_nonInheritedData->RareData->TransformStyleForcedToFlat != flat)
    {
      _nonInheritedData.Access().RareData.Access().TransformStyleForcedToFlat = flat;
    }
  }

  inline void ComputedStyleBase::SetNativeAppearanceDisabled(bool disabled) noexcept
  {
    if (_nonInheritedData->RareData->NativeAppearanceDisabled != disabled)
    {
      _nonInheritedData.Access().RareData.Access().NativeAppearanceDisabled = disabled;
    }
  }

  inline void ComputedStyleBase::SetIsPopoverInvoker() noexcept
  {
    if (!_nonInheritedData->RareData->IsPopoverInvoker)
    {
      _nonInheritedData.Access().RareData.Access().IsPopoverInvoker = true;
    }
  }

#pragma endregion

#pragma region Pseudo-elements

  inline void ComputedStyleBase::SetHasPseudoStyles(EnumSet<css::PseudoElementType> types) noexcept
  {
    krys_debug_assert(types);
    krys_debug_assert(types.ContainsOnly(css::AllPublicPseudoElementTypes));
    _nonInheritedFlags.PseudoBits = types.ToRaw();
  }

  inline void
    ComputedStyleBase::SetPseudoElementIdentifier(Maybe<PseudoElementIdentifier> identifier) noexcept
  {
    // The type is stored plus one, so that 0 is an element's style.
    _nonInheritedFlags.PseudoElementType = identifier ? ToUnderlying(identifier->Type) + 1 : 0;
    auto nameArgument = identifier ? krys::move(identifier->NameArgument) : CSSOMStringAtom {null};
    if (_nonInheritedData->RareData->PseudoElementNameArgument != nameArgument)
    {
      _nonInheritedData.Access().RareData.Access().PseudoElementNameArgument = krys::move(nameArgument);
    }
  }

#pragma endregion

#pragma region Zoom

  inline void ComputedStyleBase::SetDeviceScaleFactor(float factor) noexcept
  {
    if (_rareInheritedData->DeviceScaleFactor != factor)
    {
      _rareInheritedData.Access().DeviceScaleFactor = factor;
    }
  }

  inline void ComputedStyleBase::SetUseSVGZoomRulesForLength(bool use) noexcept
  {
    if (_nonInheritedData->RareData->UseSVGZoomRulesForLength != use)
    {
      _nonInheritedData.Access().RareData.Access().UseSVGZoomRulesForLength = use;
    }
  }

  inline bool ComputedStyleBase::SetUsedZoom(float zoom) noexcept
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
  void ComputedStyleBase::UpdateFontDescription(TUpdate update) noexcept
  {
    auto description = GetFontDescription();
    update(description);
    SetFontDescription(krys::move(description));
  }

#pragma endregion

#pragma region Values of several properties

  // The `Ensure` accessors return a value to change in place, copying the groups it's in if they're shared.

  inline computed::Animations &ComputedStyleBase::EnsureAnimations() noexcept
  {
    return MutableAnimationsNonInheritedData().Animations.Access();
  }

  inline computed::Transitions &ComputedStyleBase::EnsureTransitions() noexcept
  {
    return MutableTransitionsNonInheritedData().Transitions.Access();
  }

  inline computed::BackgroundLayers &ComputedStyleBase::EnsureBackgroundLayers() noexcept
  {
    return MutableBackgroundsNonInheritedData().BackgroundLayers.Access();
  }

  inline void ComputedStyleBase::SetBackgroundLayers(computed::BackgroundLayers layers) noexcept
  {
    if (BackgroundsNonInheritedData().BackgroundLayers != layers)
    {
      MutableBackgroundsNonInheritedData().BackgroundLayers = krys::move(layers);
    }
  }

  inline computed::MaskLayers &ComputedStyleBase::EnsureMaskLayers() noexcept
  {
    return MutableMaskingNonInheritedData().MaskLayers.Access();
  }

  inline void ComputedStyleBase::SetMaskLayers(computed::MaskLayers layers) noexcept
  {
    if (MaskingNonInheritedData().MaskLayers != layers)
    {
      MutableMaskingNonInheritedData().MaskLayers = krys::move(layers);
    }
  }

  inline void ComputedStyleBase::SetBorderTop(computed::BorderSide side) noexcept
  {
    if (BordersNonInheritedData().BorderTop != side)
    {
      MutableBordersNonInheritedData().BorderTop = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderRight(computed::BorderSide side) noexcept
  {
    if (BordersNonInheritedData().BorderRight != side)
    {
      MutableBordersNonInheritedData().BorderRight = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderBottom(computed::BorderSide side) noexcept
  {
    if (BordersNonInheritedData().BorderBottom != side)
    {
      MutableBordersNonInheritedData().BorderBottom = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderLeft(computed::BorderSide side) noexcept
  {
    if (BordersNonInheritedData().BorderLeft != side)
    {
      MutableBordersNonInheritedData().BorderLeft = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderRadius(computed::BorderRadiusValue radius) noexcept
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

  inline void ComputedStyleBase::SetBorderImage(computed::BorderImage image) noexcept
  {
    if (BordersNonInheritedData().BorderImage != image)
    {
      MutableBordersNonInheritedData().BorderImage = krys::move(image);
    }
  }

  inline void ComputedStyleBase::SetMaskBorder(computed::MaskBorder maskBorder) noexcept
  {
    if (MaskingNonInheritedData().MaskBorder != maskBorder)
    {
      MutableMaskingNonInheritedData().MaskBorder = krys::move(maskBorder);
    }
  }

  inline void ComputedStyleBase::SetInsetBox(computed::InsetBox box) noexcept
  {
    if (PositionNonInheritedData().Inset != box)
    {
      MutablePositionNonInheritedData().Inset = krys::move(box);
    }
  }

  inline void ComputedStyleBase::SetMarginBox(computed::MarginBox box) noexcept
  {
    if (BoxNonInheritedData().Margin != box)
    {
      MutableBoxNonInheritedData().Margin = krys::move(box);
    }
  }

  inline void ComputedStyleBase::SetPaddingBox(computed::PaddingBox box) noexcept
  {
    if (BoxNonInheritedData().Padding != box)
    {
      MutableBoxNonInheritedData().Padding = krys::move(box);
    }
  }

#pragma endregion

  // MARK: - Module data

  inline computed::AlignNonInheritedData &ComputedStyleBase::MutableAlignNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Align;
  }

  inline computed::AnchorPositionNonInheritedData &
    ComputedStyleBase::MutableAnchorPositionNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().AnchorPosition;
  }

  inline computed::AnimationsNonInheritedData &ComputedStyleBase::MutableAnimationsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Animations;
  }

  inline computed::BackgroundsNonInheritedData &
    ComputedStyleBase::MutableBackgroundsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Backgrounds;
  }

  inline computed::BordersNonInheritedData &ComputedStyleBase::MutableBordersNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Borders;
  }

  inline computed::BoxNonInheritedData &ComputedStyleBase::MutableBoxNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Box;
  }

  inline computed::BreakInheritedData &ComputedStyleBase::MutableBreakInheritedData() noexcept
  {
    return _rareInheritedData.Access().Break;
  }

  inline computed::BreakNonInheritedData &ComputedStyleBase::MutableBreakNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Break;
  }

  inline computed::ColorAdjustInheritedData &ComputedStyleBase::MutableColorAdjustInheritedData() noexcept
  {
    return _rareInheritedData.Access().ColorAdjust;
  }

  inline computed::ColorHDRInheritedData &ComputedStyleBase::MutableColorHDRInheritedData() noexcept
  {
    return _rareInheritedData.Access().ColorHDR;
  }

  inline computed::ColorNonInheritedData &ComputedStyleBase::MutableColorNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Color;
  }

  inline computed::CompositingNonInheritedData &
    ComputedStyleBase::MutableCompositingNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Compositing;
  }

  inline computed::ContainNonInheritedData &ComputedStyleBase::MutableContainNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Contain;
  }

  inline computed::ContentInheritedData &ComputedStyleBase::MutableContentInheritedData() noexcept
  {
    return _rareInheritedData.Access().Content;
  }

  inline computed::ContentNonInheritedData &ComputedStyleBase::MutableContentNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Content;
  }

  inline computed::CSS2NonInheritedData &ComputedStyleBase::MutableCSS2NonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().CSS2;
  }

  inline computed::DisplayNonInheritedData &ComputedStyleBase::MutableDisplayNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Display;
  }

  inline computed::FillStrokeInheritedData &ComputedStyleBase::MutableFillStrokeInheritedData() noexcept
  {
    return _rareInheritedData.Access().FillStroke;
  }

  inline computed::FilterEffectsInheritedData &ComputedStyleBase::MutableFilterEffectsInheritedData() noexcept
  {
    return _rareInheritedData.Access().FilterEffects;
  }

  inline computed::FilterEffectsNonInheritedData &
    ComputedStyleBase::MutableFilterEffectsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().FilterEffects;
  }

  inline computed::FlexboxNonInheritedData &ComputedStyleBase::MutableFlexboxNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Flexbox;
  }

  inline computed::FontsInheritedData &ComputedStyleBase::MutableFontsInheritedData() noexcept
  {
    return _rareInheritedData.Access().Fonts;
  }

  inline computed::FormsNonInheritedData &ComputedStyleBase::MutableFormsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Forms;
  }

  inline computed::GapsNonInheritedData &ComputedStyleBase::MutableGapsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Gaps;
  }

  inline computed::GridNonInheritedData &ComputedStyleBase::MutableGridNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Grid;
  }

  inline computed::ImagesInheritedData &ComputedStyleBase::MutableImagesInheritedData() noexcept
  {
    return _rareInheritedData.Access().Images;
  }

  inline computed::ImagesNonInheritedData &ComputedStyleBase::MutableImagesNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Images;
  }

  inline computed::InlineInheritedData &ComputedStyleBase::MutableInlineInheritedData() noexcept
  {
    return _rareInheritedData.Access().Inline;
  }

  inline computed::InlineNonInheritedData &ComputedStyleBase::MutableInlineNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Inline;
  }

  inline computed::ListsInheritedData &ComputedStyleBase::MutableListsInheritedData() noexcept
  {
    return _rareInheritedData.Access().Lists;
  }

  inline computed::ListsNonInheritedData &ComputedStyleBase::MutableListsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Lists;
  }

  inline computed::MaskingInheritedData &ComputedStyleBase::MutableMaskingInheritedData() noexcept
  {
    return _rareInheritedData.Access().Masking;
  }

  inline computed::MaskingNonInheritedData &ComputedStyleBase::MutableMaskingNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Masking;
  }

  inline computed::MathMLInheritedData &ComputedStyleBase::MutableMathMLInheritedData() noexcept
  {
    return _rareInheritedData.Access().MathML;
  }

  inline computed::MotionNonInheritedData &ComputedStyleBase::MutableMotionNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Motion;
  }

  inline computed::MulticolNonInheritedData &ComputedStyleBase::MutableMulticolNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Multicol;
  }

  inline computed::OverflowInheritedData &ComputedStyleBase::MutableOverflowInheritedData() noexcept
  {
    return _rareInheritedData.Access().Overflow;
  }

  inline computed::OverflowNonInheritedData &ComputedStyleBase::MutableOverflowNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Overflow;
  }

  inline computed::OverscrollNonInheritedData &ComputedStyleBase::MutableOverscrollNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Overscroll;
  }

  inline computed::PointerEventsNonInheritedData &
    ComputedStyleBase::MutablePointerEventsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().PointerEvents;
  }

  inline computed::PositionNonInheritedData &ComputedStyleBase::MutablePositionNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Position;
  }

  inline computed::RhythmNonInheritedData &ComputedStyleBase::MutableRhythmNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Rhythm;
  }

  inline computed::RubyInheritedData &ComputedStyleBase::MutableRubyInheritedData() noexcept
  {
    return _rareInheritedData.Access().Ruby;
  }

  inline computed::ScrollAnchoringNonInheritedData &
    ComputedStyleBase::MutableScrollAnchoringNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().ScrollAnchoring;
  }

  inline computed::ScrollAnimationsNonInheritedData &
    ComputedStyleBase::MutableScrollAnimationsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().ScrollAnimations;
  }

  inline computed::ScrollbarsInheritedData &ComputedStyleBase::MutableScrollbarsInheritedData() noexcept
  {
    return _rareInheritedData.Access().Scrollbars;
  }

  inline computed::ScrollbarsNonInheritedData &ComputedStyleBase::MutableScrollbarsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Scrollbars;
  }

  inline computed::ScrollSnapNonInheritedData &ComputedStyleBase::MutableScrollSnapNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().ScrollSnap;
  }

  inline computed::ShapesNonInheritedData &ComputedStyleBase::MutableShapesNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Shapes;
  }

  inline computed::SizingNonInheritedData &ComputedStyleBase::MutableSizingNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Sizing;
  }

  inline computed::SpeechInheritedData &ComputedStyleBase::MutableSpeechInheritedData() noexcept
  {
    return _rareInheritedData.Access().Speech;
  }

  inline computed::SVGInheritedData &ComputedStyleBase::MutableSVGInheritedData() noexcept
  {
    return _rareInheritedData.Access().SVG;
  }

  inline computed::SVGNonInheritedData &ComputedStyleBase::MutableSVGNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().SVG;
  }

  inline computed::TablesInheritedData &ComputedStyleBase::MutableTablesInheritedData() noexcept
  {
    return _rareInheritedData.Access().Tables;
  }

  inline computed::TablesNonInheritedData &ComputedStyleBase::MutableTablesNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Tables;
  }

  inline computed::TextDecorationInheritedData &
    ComputedStyleBase::MutableTextDecorationInheritedData() noexcept
  {
    return _rareInheritedData.Access().TextDecoration;
  }

  inline computed::TextDecorationNonInheritedData &
    ComputedStyleBase::MutableTextDecorationNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().TextDecoration;
  }

  inline computed::TextInheritedData &ComputedStyleBase::MutableTextInheritedData() noexcept
  {
    return _rareInheritedData.Access().Text;
  }

  inline computed::TextNonInheritedData &ComputedStyleBase::MutableTextNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Text;
  }

  inline computed::TransformsNonInheritedData &ComputedStyleBase::MutableTransformsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Transforms;
  }

  inline computed::TransitionsNonInheritedData &
    ComputedStyleBase::MutableTransitionsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Transitions;
  }

  inline computed::UIInheritedData &ComputedStyleBase::MutableUIInheritedData() noexcept
  {
    return _rareInheritedData.Access().UI;
  }

  inline computed::UINonInheritedData &ComputedStyleBase::MutableUINonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().UI;
  }

  inline used::AnchorPositionNonInheritedData &
    ComputedStyleBase::MutableUsedAnchorPositionNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().UsedAnchorPosition;
  }

  inline used::ContainInheritedData &ComputedStyleBase::MutableUsedContainInheritedData() noexcept
  {
    return _rareInheritedData.Access().UsedContain;
  }

  inline used::CSS2NonInheritedData &ComputedStyleBase::MutableUsedCSS2NonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().UsedCSS2;
  }

  inline used::PointerEventsInheritedData &ComputedStyleBase::MutableUsedPointerEventsInheritedData() noexcept
  {
    return _rareInheritedData.Access().UsedPointerEvents;
  }

  inline used::ScrollAnimationsNonInheritedData &
    ComputedStyleBase::MutableUsedScrollAnimationsNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().UsedScrollAnimations;
  }

  inline used::TextDecorationInheritedData &
    ComputedStyleBase::MutableUsedTextDecorationInheritedData() noexcept
  {
    return _rareInheritedData.Access().UsedTextDecoration;
  }

  inline used::UINonInheritedData &ComputedStyleBase::MutableUsedUINonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().UsedUI;
  }

  inline used::ViewportInheritedData &ComputedStyleBase::MutableUsedViewportInheritedData() noexcept
  {
    return _rareInheritedData.Access().UsedViewport;
  }

  inline computed::ViewportNonInheritedData &ComputedStyleBase::MutableViewportNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Viewport;
  }

  inline computed::WillChangeNonInheritedData &ComputedStyleBase::MutableWillChangeNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().WillChange;
  }

  inline computed::WritingModesInheritedData &ComputedStyleBase::MutableWritingModesInheritedData() noexcept
  {
    return _rareInheritedData.Access().WritingModes;
  }

  inline computed::WritingModesNonInheritedData &
    ComputedStyleBase::MutableWritingModesNonInheritedData() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().WritingModes;
  }
}
