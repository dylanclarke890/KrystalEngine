/*
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleMiscNonInheritedData.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleFilterData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleFlexibleBoxData.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleMultiColData.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleTransformData.hpp"

namespace krys::web
{
  StyleMiscNonInheritedData::StyleMiscNonInheritedData() noexcept
      : Opacity(css::computed::InitialOpacity()), FlexibleBox(StyleFlexibleBoxData::Create()),
        MultiCol(StyleMultiColData::Create()), Filter(StyleFilterData::Create()),
        Transform(StyleTransformData::Create()), Mask(css::keywords::None {}),
        Animations(css::keywords::None {}), Transitions(css::keywords::All {}),
        Content(css::computed::InitialContent()), BoxShadow(css::computed::InitialBoxShadow()),
        AspectRatio(css::computed::InitialAspectRatio()), AlignItems(css::computed::InitialAlignItems()),
        AlignContent(css::computed::InitialAlignContent()), AlignSelf(css::computed::InitialAlignSelf()),
        JustifyItems(css::computed::InitialJustifyItems()),
        JustifyContent(css::computed::InitialJustifyContent()),
        JustifySelf(css::computed::InitialJustifySelf()),
        ObjectPosition(css::computed::InitialObjectPosition()), Order(css::computed::InitialOrder()),
        TableLayout(static_cast<unsigned>(css::computed::InitialTableLayout())),
        Appearance(static_cast<unsigned>(css::computed::InitialAppearance())),
        UsedAppearance(static_cast<unsigned>(css::computed::InitialAppearance())),
        TextOverflow(static_cast<unsigned>(css::computed::InitialTextOverflow())),
        UserDrag(static_cast<unsigned>(css::computed::InitialUserDrag())),
        ObjectFit(static_cast<unsigned>(css::computed::InitialObjectFit())),
        Resize(static_cast<unsigned>(css::computed::InitialResize()))
  {
  }

  StyleMiscNonInheritedData::StyleMiscNonInheritedData(const StyleMiscNonInheritedData &o) noexcept
      : Opacity(o.Opacity), FlexibleBox(o.FlexibleBox), MultiCol(o.MultiCol), Filter(o.Filter),
        Transform(o.Transform), Mask(o.Mask), Animations(o.Animations), Transitions(o.Transitions),
        Content(o.Content), BoxShadow(o.BoxShadow), AspectRatio(o.AspectRatio), AlignItems(o.AlignItems),
        AlignContent(o.AlignContent), AlignSelf(o.AlignSelf), JustifyItems(o.JustifyItems),
        JustifyContent(o.JustifyContent), JustifySelf(o.JustifySelf), ObjectPosition(o.ObjectPosition),
        Order(o.Order), HasAttrContent(o.HasAttrContent),
        HasDisplayAffectedByAnimations(o.HasDisplayAffectedByAnimations),
        HasExplicitlySetColorScheme(o.HasExplicitlySetColorScheme),
        HasExplicitlySetDirection(o.HasExplicitlySetDirection),
        HasExplicitlySetWritingMode(o.HasExplicitlySetWritingMode), TableLayout(o.TableLayout),
        Appearance(o.Appearance), UsedAppearance(o.UsedAppearance), TextOverflow(o.TextOverflow),
        UserDrag(o.UserDrag), ObjectFit(o.ObjectFit), Resize(o.Resize)
  {
  }

  StyleMiscNonInheritedData::~StyleMiscNonInheritedData() noexcept = default;

  Ref<StyleMiscNonInheritedData> StyleMiscNonInheritedData::Copy() const noexcept
  {
    return AdoptRef(*new StyleMiscNonInheritedData(*this));
  }

  bool StyleMiscNonInheritedData::operator==(const StyleMiscNonInheritedData &o) const noexcept
  {
    return Opacity == o.Opacity && FlexibleBox == o.FlexibleBox && MultiCol == o.MultiCol
           && Filter == o.Filter && Transform == o.Transform && Mask == o.Mask && Animations == o.Animations
           && Transitions == o.Transitions && Content == o.Content && BoxShadow == o.BoxShadow
           && AspectRatio == o.AspectRatio && AlignItems == o.AlignItems && AlignContent == o.AlignContent
           && AlignSelf == o.AlignSelf && JustifyItems == o.JustifyItems && JustifyContent == o.JustifyContent
           && JustifySelf == o.JustifySelf && ObjectPosition == o.ObjectPosition && Order == o.Order
           && HasAttrContent == o.HasAttrContent
           && HasDisplayAffectedByAnimations == o.HasDisplayAffectedByAnimations
           && HasExplicitlySetColorScheme == o.HasExplicitlySetColorScheme
           && HasExplicitlySetDirection == o.HasExplicitlySetDirection
           && HasExplicitlySetWritingMode == o.HasExplicitlySetWritingMode && TableLayout == o.TableLayout
           && Appearance == o.Appearance && UsedAppearance == o.UsedAppearance
           && TextOverflow == o.TextOverflow && UserDrag == o.UserDrag && ObjectFit == o.ObjectFit
           && Resize == o.Resize;
  }

  bool StyleMiscNonInheritedData::HasFilters() const noexcept
  {
    return !Filter->Filter.IsNone();
  }
}
