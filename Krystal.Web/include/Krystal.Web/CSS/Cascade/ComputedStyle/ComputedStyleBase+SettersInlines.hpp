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
    if (_nonInheritedData->RareData->Display.EffectiveDisplay != display)
    {
      _nonInheritedData.Access().RareData.Access().Display.EffectiveDisplay = display;
    }
  }

  inline void ComputedStyleBase::SetUsedAppearance(computed::Appearance appearance) noexcept
  {
    if (_nonInheritedData->RareData->UsedUI.Appearance != appearance)
    {
      _nonInheritedData.Access().RareData.Access().UsedUI.Appearance = appearance;
    }
  }

  inline void
    ComputedStyleBase::SetUsedContentVisibility(computed::ContentVisibility contentVisibility) noexcept
  {
    if (_rareInheritedData->UsedContain.ContentVisibility != contentVisibility)
    {
      _rareInheritedData.Access().UsedContain.ContentVisibility = contentVisibility;
    }
  }

  inline void ComputedStyleBase::SetUsedTouchAction(computed::TouchAction touchAction) noexcept
  {
    if (_rareInheritedData->UsedPointerEvents.TouchAction != touchAction)
    {
      _rareInheritedData.Access().UsedPointerEvents.TouchAction = touchAction;
    }
  }

  inline void ComputedStyleBase::SetUsedZIndex(computed::ZIndex zIndex) noexcept
  {
    if (_nonInheritedData->RareData->UsedCSS2.ZIndex != zIndex)
    {
      _nonInheritedData.Access().RareData.Access().UsedCSS2.ZIndex = zIndex;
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
    if (_nonInheritedData->RareData->UsedAnchorPosition.PositionOptionIndex != index)
    {
      _nonInheritedData.Access().RareData.Access().UsedAnchorPosition.PositionOptionIndex = index;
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
    if (_rareInheritedData->UsedViewport.Zoom == zoom)
    {
      return false;
    }
    _rareInheritedData.Access().UsedViewport.Zoom = zoom;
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
    return _nonInheritedData.Access().RareData.Access().Animations.Animations.Access();
  }

  inline computed::Transitions &ComputedStyleBase::EnsureTransitions() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Transitions.Transitions.Access();
  }

  inline computed::BackgroundLayers &ComputedStyleBase::EnsureBackgroundLayers() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Backgrounds.BackgroundLayers.Access();
  }

  inline void ComputedStyleBase::SetBackgroundLayers(computed::BackgroundLayers layers) noexcept
  {
    if (_nonInheritedData->RareData->Backgrounds.BackgroundLayers != layers)
    {
      _nonInheritedData.Access().RareData.Access().Backgrounds.BackgroundLayers = krys::move(layers);
    }
  }

  inline computed::MaskLayers &ComputedStyleBase::EnsureMaskLayers() noexcept
  {
    return _nonInheritedData.Access().RareData.Access().Masking.MaskLayers.Access();
  }

  inline void ComputedStyleBase::SetMaskLayers(computed::MaskLayers layers) noexcept
  {
    if (_nonInheritedData->RareData->Masking.MaskLayers != layers)
    {
      _nonInheritedData.Access().RareData.Access().Masking.MaskLayers = krys::move(layers);
    }
  }

  inline void ComputedStyleBase::SetBorderTop(computed::BorderSide side) noexcept
  {
    if (_nonInheritedData->RareData->Borders.BorderTop != side)
    {
      _nonInheritedData.Access().RareData.Access().Borders.BorderTop = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderRight(computed::BorderSide side) noexcept
  {
    if (_nonInheritedData->RareData->Borders.BorderRight != side)
    {
      _nonInheritedData.Access().RareData.Access().Borders.BorderRight = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderBottom(computed::BorderSide side) noexcept
  {
    if (_nonInheritedData->RareData->Borders.BorderBottom != side)
    {
      _nonInheritedData.Access().RareData.Access().Borders.BorderBottom = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderLeft(computed::BorderSide side) noexcept
  {
    if (_nonInheritedData->RareData->Borders.BorderLeft != side)
    {
      _nonInheritedData.Access().RareData.Access().Borders.BorderLeft = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderRadius(computed::BorderRadiusValue radius) noexcept
  {
    const auto &radii = _nonInheritedData->RareData->Borders.BorderRadii;
    if (radii.TopLeft() == radius && radii.TopRight() == radius && radii.BottomRight() == radius
        && radii.BottomLeft() == radius)
    {
      return;
    }
    auto &writable = _nonInheritedData.Access().RareData.Access().Borders.BorderRadii;
    writable.TopLeft() = radius;
    writable.TopRight() = radius;
    writable.BottomRight() = radius;
    writable.BottomLeft() = krys::move(radius);
  }

  inline void ComputedStyleBase::SetBorderImage(computed::BorderImage image) noexcept
  {
    if (_nonInheritedData->RareData->Borders.BorderImage != image)
    {
      _nonInheritedData.Access().RareData.Access().Borders.BorderImage = krys::move(image);
    }
  }

  inline void ComputedStyleBase::SetMaskBorder(computed::MaskBorder maskBorder) noexcept
  {
    if (_nonInheritedData->RareData->Masking.MaskBorder != maskBorder)
    {
      _nonInheritedData.Access().RareData.Access().Masking.MaskBorder = krys::move(maskBorder);
    }
  }

  inline void ComputedStyleBase::SetInsetBox(computed::InsetBox box) noexcept
  {
    if (_nonInheritedData->RareData->Position.Inset != box)
    {
      _nonInheritedData.Access().RareData.Access().Position.Inset = krys::move(box);
    }
  }

  inline void ComputedStyleBase::SetMarginBox(computed::MarginBox box) noexcept
  {
    if (_nonInheritedData->RareData->Box.Margin != box)
    {
      _nonInheritedData.Access().RareData.Access().Box.Margin = krys::move(box);
    }
  }

  inline void ComputedStyleBase::SetPaddingBox(computed::PaddingBox box) noexcept
  {
    if (_nonInheritedData->RareData->Box.Padding != box)
    {
      _nonInheritedData.Access().RareData.Access().Box.Padding = krys::move(box);
    }
  }

#pragma endregion
}
