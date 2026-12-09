/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005, 2006, 2007, 2008, 2009, 2010, 2011, 2012, 2013 Apple Inc. All rights reserved.
 * Copyright (C) 2007 Alexey Proskuryakov <ap@webkit.org>
 * Copyright (C) 2007, 2008 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008, 2009 Torch Mobile Inc. All rights reserved. (http://www.torchmobile.com/)
 * Copyright (c) 2011, Code Aurora Forum. All rights reserved.
 * Copyright (C) Research In Motion Limited 2011. All rights reserved.
 * Copyright (C) 2012 Google Inc. All rights reserved.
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

#include "Krystal.Web/Css/Resolution/ResolveForDocument.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/Css/Cascade/StyleAdjuster.hpp"
#include "Krystal.Web/Css/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/Css/Fonts/FontSizeFunctions.hpp"
#include "Krystal.Web/Css/Fonts/GenericFontFamilyNames.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Page/Frame.hpp"
#include "Krystal.Web/Page/Settings.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Svg/SVGDocument.hpp"

namespace krys::web::css
{
  RenderStyle ResolveForDocument(const Document &document) noexcept
  {
    auto documentStyle = RenderStyle::Create();

    documentStyle.SetDisplay(css::computed::Display::Block);
    if (auto *frame = document.Frame())
    {
      documentStyle.SetZoom(!document.Printing() ? frame->PageZoomFactor() : 1);
      documentStyle.SetPageScaleTransform(frame->FrameScaleFactor());
    }

    // This overrides any -internal-user-modify inherited from the parent iframe.
    documentStyle.SetUserModify(document.InDesignMode() ? css::computed::UserModify::ReadWrite
                                                        : css::computed::UserModify::ReadOnly);

    StyleAdjuster::AdjustEventListenerRegionTypesForRootStyle(documentStyle, document);

    auto fontDescription = [&]()
    {
      auto &settings = document.GetSettings().Values;

      FontCascadeDescription fontDescription;
      fontDescription.Locale = FontLocale {StringAtom(document.ContentLanguage())};
      fontDescription.Families[0] = css::generic_font_family_names::StandardFamily();
      // FIXME: We need evaluationTimeZoomEnabled to be accessible from FontDescription, not only from
      // RenderStyle. Would it be weird to move it to FontDescription (which is already accessible from
      // RenderStyle)?
      fontDescription.EvaluationTimeZoomEnabled = settings.EvaluationTimeZoomEnabled;

      fontDescription.SetKeywordSizeFromIdentifier(css::ValueId::Medium);
      int32 size =
        static_cast<int32>(FontSizeForKeyword(static_cast<uint32>(css::ValueId::Medium), false, document));
      fontDescription.SpecifiedSize = static_cast<float>(size);
      bool useSVGZoomRules = Is<SVGDocument>(document);
      auto computedFontSize = ComputedFontSizeFromSpecifiedSize(
        static_cast<float>(size), fontDescription.IsAbsoluteSize, useSVGZoomRules, &documentStyle, document);
      fontDescription.SetComputedSize(computedFontSize.Size, computedFontSize.UsedZoomFactor);

      auto [fontOrientation, glyphOrientation] = documentStyle.FontAndGlyphOrientation();
      fontDescription.Orientation = fontOrientation;
      fontDescription.NonCJKOrientation = glyphOrientation;
      return fontDescription;
    }();

    auto fontCascade = FontCascade {krys::move(fontDescription), documentStyle.GetFontCascade()};

    // We don't just call setFontDescription() because we need to provide the fontSelector to the FontCascade.
    fontCascade.Update(ShareRefPtr<FontSelector>(&document.GetFontSelector()));
    documentStyle.SetFontCascade(krys::move(fontCascade));

    documentStyle.SetEvaluationTimeZoomEnabled(document.GetSettings().Values.EvaluationTimeZoomEnabled);

    documentStyle.SetDeviceScaleFactor(document.DeviceScaleFactor());

    return documentStyle;
  }
}
