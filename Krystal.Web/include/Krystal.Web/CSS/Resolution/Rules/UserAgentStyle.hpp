/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 * Copyright (C) 2003-2025 Apple Inc. All rights reserved.
 * Copyright (C) 2013 Google Inc. All rights reserved.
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

#include "Krystal.Core/Numeric.hpp"

namespace krys::web::css
{
  class StyleSheetContents;
}

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  class RuleSet;

  /// @brief The user agent style sheets and the rule sets built from them, shared by every document. Sheets
  /// for SVG, MathML and some HTML features are added when the first element that needs them is styled, which
  /// builds the default rule sets again.
  class UserAgentStyle
  {
  public:
    static RuleSet *DefaultStyle;
    static RuleSet *DefaultQuirksStyle;
    static RuleSet *DefaultPrintStyle;
    static uint32 DefaultStyleVersion;

    static StyleSheetContents *DefaultStyleSheet;
    static StyleSheetContents *QuirksStyleSheet;
    static StyleSheetContents *SVGStyleSheet;
    static StyleSheetContents *MathMLStyleSheet;
    static StyleSheetContents *MathMLCoreExtrasStyleSheet;
    static StyleSheetContents *MathMLFontSizeMathStyleSheet;
    static StyleSheetContents *MediaQueryStyleSheet;
    static StyleSheetContents *HorizontalFormControlsStyleSheet;
    static StyleSheetContents *PopoverStyleSheet;
    static StyleSheetContents *CounterStylesStyleSheet;

    static void InitDefaultStyleSheet() noexcept;

    static void EnsureDefaultStyleSheetsForElement(const Element &element) noexcept;

  private:
    /// @brief Builds the default rule sets and the media query sheet again from every sheet loaded so far.
    static void BuildDefaultStyle() noexcept;
  };
}
