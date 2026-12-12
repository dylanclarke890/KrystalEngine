#pragma once

#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleBase+GettersInlines.hpp"
#include "Krystal.Web/Css/Pseudo/PseudoElementType.hpp"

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
    if (!_nonInheritedData->MiscData->HasDisplayAffectedByAnimations)
    {
      _nonInheritedData.Access().MiscData.Access().HasDisplayAffectedByAnimations = true;
    }
  }

  inline void ComputedStyleBase::SetHasAttrContent() noexcept
  {
    if (!_nonInheritedData->MiscData->HasAttrContent)
    {
      _nonInheritedData.Access().MiscData.Access().HasAttrContent = true;
    }
  }

#pragma endregion

#pragma region Used values

  inline void ComputedStyleBase::SetEffectiveDisplay(computed::Display display) noexcept
  {
    _nonInheritedFlags.EffectiveDisplay = ToUnderlying(display);
  }

  inline void ComputedStyleBase::SetUsedAppearance(computed::Appearance appearance) noexcept
  {
    if (_nonInheritedData->MiscData->UsedAppearance != ToUnderlying(appearance))
    {
      _nonInheritedData.Access().MiscData.Access().UsedAppearance = ToUnderlying(appearance);
    }
  }

  inline void
    ComputedStyleBase::SetUsedContentVisibility(computed::ContentVisibility contentVisibility) noexcept
  {
    if (_rareInheritedData->UsedContentVisibility != ToUnderlying(contentVisibility))
    {
      _rareInheritedData.Access().UsedContentVisibility = ToUnderlying(contentVisibility);
    }
  }

  inline void ComputedStyleBase::SetUsedTouchAction(computed::TouchAction touchAction) noexcept
  {
    if (_rareInheritedData->UsedTouchAction != touchAction)
    {
      _rareInheritedData.Access().UsedTouchAction = touchAction;
    }
  }

  inline void ComputedStyleBase::SetUsedZIndex(computed::ZIndex zIndex) noexcept
  {
    if (_nonInheritedData->BoxData->UsedZIndex != zIndex)
    {
      _nonInheritedData.Access().BoxData.Access().UsedZIndex = zIndex;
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
    if (_nonInheritedData->RareData->UsedPositionOptionIndex != index)
    {
      _nonInheritedData.Access().RareData.Access().UsedPositionOptionIndex = index;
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
    if (_rareInheritedData->UsedZoom == zoom)
    {
      return false;
    }
    _rareInheritedData.Access().UsedZoom = zoom;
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
    return _nonInheritedData.Access().MiscData.Access().Animations.Access();
  }

  inline computed::Transitions &ComputedStyleBase::EnsureTransitions() noexcept
  {
    return _nonInheritedData.Access().MiscData.Access().Transitions.Access();
  }

  inline computed::BackgroundLayers &ComputedStyleBase::EnsureBackgroundLayers() noexcept
  {
    return _nonInheritedData.Access().BackgroundData.Access().Background.Access();
  }

  inline void ComputedStyleBase::SetBackgroundLayers(computed::BackgroundLayers layers) noexcept
  {
    if (_nonInheritedData->BackgroundData->Background != layers)
    {
      _nonInheritedData.Access().BackgroundData.Access().Background = krys::move(layers);
    }
  }

  inline computed::MaskLayers &ComputedStyleBase::EnsureMaskLayers() noexcept
  {
    return _nonInheritedData.Access().MiscData.Access().Mask.Access();
  }

  inline void ComputedStyleBase::SetMaskLayers(computed::MaskLayers layers) noexcept
  {
    if (_nonInheritedData->MiscData->Mask != layers)
    {
      _nonInheritedData.Access().MiscData.Access().Mask = krys::move(layers);
    }
  }

  inline void ComputedStyleBase::SetBorderTop(computed::BorderSide side) noexcept
  {
    if (_nonInheritedData->SurroundData->BorderTop != side)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderTop = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderRight(computed::BorderSide side) noexcept
  {
    if (_nonInheritedData->SurroundData->BorderRight != side)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderRight = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderBottom(computed::BorderSide side) noexcept
  {
    if (_nonInheritedData->SurroundData->BorderBottom != side)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderBottom = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderLeft(computed::BorderSide side) noexcept
  {
    if (_nonInheritedData->SurroundData->BorderLeft != side)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderLeft = krys::move(side);
    }
  }

  inline void ComputedStyleBase::SetBorderRadius(computed::BorderRadiusValue radius) noexcept
  {
    const auto &radii = _nonInheritedData->SurroundData->BorderRadii;
    if (radii.TopLeft() == radius && radii.TopRight() == radius && radii.BottomRight() == radius
        && radii.BottomLeft() == radius)
    {
      return;
    }
    auto &writable = _nonInheritedData.Access().SurroundData.Access().BorderRadii;
    writable.TopLeft() = radius;
    writable.TopRight() = radius;
    writable.BottomRight() = radius;
    writable.BottomLeft() = krys::move(radius);
  }

  inline void ComputedStyleBase::SetBorderImage(computed::BorderImage image) noexcept
  {
    if (_nonInheritedData->SurroundData->BorderImage->BorderImage != image)
    {
      _nonInheritedData.Access().SurroundData.Access().BorderImage.Access().BorderImage = krys::move(image);
    }
  }

  inline void ComputedStyleBase::SetMaskBorder(computed::MaskBorder maskBorder) noexcept
  {
    if (_nonInheritedData->RareData->MaskBorder->MaskBorder != maskBorder)
    {
      _nonInheritedData.Access().RareData.Access().MaskBorder.Access().MaskBorder = krys::move(maskBorder);
    }
  }

  inline void ComputedStyleBase::SetInsetBox(computed::InsetBox box) noexcept
  {
    if (_nonInheritedData->SurroundData->Inset != box)
    {
      _nonInheritedData.Access().SurroundData.Access().Inset = krys::move(box);
    }
  }

  inline void ComputedStyleBase::SetMarginBox(computed::MarginBox box) noexcept
  {
    if (_nonInheritedData->SurroundData->Margin != box)
    {
      _nonInheritedData.Access().SurroundData.Access().Margin = krys::move(box);
    }
  }

  inline void ComputedStyleBase::SetPaddingBox(computed::PaddingBox box) noexcept
  {
    if (_nonInheritedData->SurroundData->Padding != box)
    {
      _nonInheritedData.Access().SurroundData.Access().Padding = krys::move(box);
    }
  }

  inline void ComputedStyleBase::SetPerspectiveOrigin(computed::PerspectiveOrigin origin) noexcept
  {
    if (_nonInheritedData->RareData->PerspectiveOrigin != origin)
    {
      _nonInheritedData.Access().RareData.Access().PerspectiveOrigin = krys::move(origin);
    }
  }

  inline void ComputedStyleBase::SetTransformOrigin(computed::TransformOrigin origin) noexcept
  {
    if (_nonInheritedData->MiscData->Transform->Origin != origin)
    {
      _nonInheritedData.Access().MiscData.Access().Transform.Access().Origin = krys::move(origin);
    }
  }

#pragma endregion
}
