/*
 * Copyright (C) 1999 Lars Knoll (knoll@kde.org)
 *           (C) 2004-2005 Allan Sandfeld Jensen (kde@carewolf.com)
 * Copyright (C) 2006, 2007 Nicholas Shanks (webkit@nickshanks.com)
 * Copyright (C) 2005-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/CSS/Resolution/Rules/UserAgentStyle.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRule.hpp"
#include "Krystal.Web/CSS/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/UserAgentStyleSheets.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/Rendering/RenderTheme.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web::css
{
  RuleSet *UserAgentStyle::DefaultStyle;
  RuleSet *UserAgentStyle::DefaultQuirksStyle;
  RuleSet *UserAgentStyle::DefaultPrintStyle;
  uint32 UserAgentStyle::DefaultStyleVersion;

  StyleSheetContents *UserAgentStyle::DefaultStyleSheet;
  StyleSheetContents *UserAgentStyle::QuirksStyleSheet;
  StyleSheetContents *UserAgentStyle::SVGStyleSheet;
  StyleSheetContents *UserAgentStyle::MathMLStyleSheet;
  StyleSheetContents *UserAgentStyle::MathMLCoreExtrasStyleSheet;
  StyleSheetContents *UserAgentStyle::MathMLFontSizeMathStyleSheet;
  StyleSheetContents *UserAgentStyle::MediaQueryStyleSheet;
  StyleSheetContents *UserAgentStyle::PopoverStyleSheet;
  StyleSheetContents *UserAgentStyle::HorizontalFormControlsStyleSheet;
  StyleSheetContents *UserAgentStyle::CounterStylesStyleSheet;

  namespace
  {
    KRYS_NODISCARD const mq::MediaQueryEvaluator &ScreenEval() noexcept
    {
      static NeverDestroyed<const mq::MediaQueryEvaluator> staticScreenEval(u8"screen");
      return staticScreenEval;
    }

    KRYS_NODISCARD const mq::MediaQueryEvaluator &PrintEval() noexcept
    {
      static NeverDestroyed<const mq::MediaQueryEvaluator> staticPrintEval(u8"print");
      return staticPrintEval;
    }

    KRYS_NODISCARD StyleSheetContents *ParseUASheet(CSSOMStringView string) noexcept
    {
      // leak the sheet on purpose
      StyleSheetContents &sheet = *StyleSheetContents::Create(ParserContext(ParserMode::UASheet)).release();
      sheet.ParseString(CSSOMString(string));
      return &sheet;
    }

    void AddToCounterStyleRegistry(StyleSheetContents &sheet) noexcept
    {
      for (auto &rule : sheet.ChildRules())
      {
        if (auto *counterStyleRule = DynamicDowncast<CounterStyleRule>(*rule))
        {
          CounterStyleRegistry::AddUserAgentCounterStyle(counterStyleRule->Descriptors());
        }
      }
      CounterStyleRegistry::ResolveUserAgentReferences();
    }

    /// @brief Whether @p element is a form control (button, fieldset, input, output, select or textarea), a
    /// meter or a progress element.
    KRYS_NODISCARD bool IsFormControlMeterOrProgress(const Element &element) noexcept
    {
      switch (element.TagQualifiedName().TagName())
      {
        case TagName::button:
        case TagName::fieldset:
        case TagName::input:
        case TagName::output:
        case TagName::select:
        case TagName::textarea:
        case TagName::meter:
        case TagName::progress: return true;
        default:                return false;
      }
    }
  }

  void UserAgentStyle::BuildDefaultStyle() noexcept
  {
    // The sheets are added in a fixed order, so the order of appearance between them doesn't depend on which
    // elements a document styles first.
    const StyleSheetContents *sheets[] {
      DefaultStyleSheet, HorizontalFormControlsStyleSheet, PopoverStyleSheet,           SVGStyleSheet,
      MathMLStyleSheet,  MathMLCoreExtrasStyleSheet,       MathMLFontSizeMathStyleSheet};

    auto defaultStyle = RuleSet::Create();
    auto defaultPrintStyle = RuleSet::Create();
    auto mediaQueryStyleSheet = StyleSheetContents::Create(ParserContext(ParserMode::UASheet));
    for (auto *sheet : sheets)
    {
      if (!sheet)
      {
        continue;
      }

      {
        RuleSetBuilder screenBuilder(*defaultStyle, ScreenEval());
        screenBuilder.AddRulesFromSheet(*sheet);
      }

      {
        RuleSetBuilder printBuilder(*defaultPrintStyle, PrintEval());
        printBuilder.AddRulesFromSheet(*sheet);
      }

      // Build a stylesheet consisting of non-trivial media queries seen in default style.
      // Rulesets for these can't be global and need to be built in document context.
      for (auto &rule : sheet->ChildRules())
      {
        auto *mediaRule = DynamicDowncast<MediaRule>(*rule);
        if (!mediaRule)
        {
          continue;
        }
        auto &mediaQuery = mediaRule->MediaQueries();
        if (ScreenEval().Evaluate(mediaQuery))
        {
          continue;
        }
        if (PrintEval().Evaluate(mediaQuery))
        {
          continue;
        }
        mediaQueryStyleSheet->ParserAppendRule(mediaRule->Copy());
      }
    }

    // The previous rule sets are only used while an element's rules are matched, so they can go. Their rules
    // stay alive in the sheets.
    if (DefaultStyle)
    {
      auto previousStyle = AdoptRef(*DefaultStyle);
      auto previousPrintStyle = AdoptRef(*DefaultPrintStyle);
      auto previousMediaQueryStyleSheet = AdoptRef(*MediaQueryStyleSheet);
    }
    DefaultStyle = defaultStyle.release();
    DefaultPrintStyle = defaultPrintStyle.release();
    MediaQueryStyleSheet = mediaQueryStyleSheet.release();

    ++DefaultStyleVersion;
  }

  void UserAgentStyle::InitDefaultStyleSheet() noexcept
  {
    if (DefaultStyle)
    {
      return;
    }

    DefaultQuirksStyle = RuleSet::Create().release();

    auto extraDefaultStyleSheet = RenderTheme::Singleton().ExtraDefaultStyleSheet();
    if (extraDefaultStyleSheet.empty())
    {
      DefaultStyleSheet = ParseUASheet(HTMLUserAgentStyleSheet);
    }
    else
    {
      DefaultStyleSheet =
        ParseUASheet(utf8_string(HTMLUserAgentStyleSheet) + utf8_string(extraDefaultStyleSheet));
    }
    BuildDefaultStyle();

    CounterStylesStyleSheet = ParseUASheet(CounterStylesUserAgentStyleSheet);
    AddToCounterStyleRegistry(*CounterStylesStyleSheet);

    QuirksStyleSheet = ParseUASheet(QuirksUserAgentStyleSheet);

    {
      RuleSetBuilder quirkBuilder(*DefaultQuirksStyle, ScreenEval());
      quirkBuilder.AddRulesFromSheet(*QuirksStyleSheet);
    }

    ++DefaultStyleVersion;
  }

  void UserAgentStyle::EnsureDefaultStyleSheetsForElement(const Element &element) noexcept
  {
    bool added = false;
    auto add = [&](StyleSheetContents *&sheet, CSSOMStringView text)
    {
      if (!sheet)
      {
        sheet = ParseUASheet(text);
        added = true;
      }
    };

    if (Is<HTMLElement>(element))
    {
      // FIXME: The switch control style sheet, for checkboxes with the switch attribute, once there are
      // settings (SwitchControlEnabled is off by default).

      if (element.HasAttribute(u8"popover"))
      {
        add(PopoverStyleSheet, PopoverUserAgentStyleSheet);
      }

      // FIXME: Support vertical writing modes in the other form controls; only sliders have them.
      if (IsFormControlMeterOrProgress(element))
      {
        add(HorizontalFormControlsStyleSheet, HorizontalFormControlsUserAgentStyleSheet);
      }
    }
    else if (Is<SVGElement>(element))
    {
      add(SVGStyleSheet, SVGUserAgentStyleSheet);
    }
    else if (Is<MathMLElement>(element))
    {
      add(MathMLStyleSheet, MathMLUserAgentStyleSheet);
      add(MathMLCoreExtrasStyleSheet, MathMLCoreExtrasUserAgentStyleSheet);
      add(MathMLFontSizeMathStyleSheet, MathMLFontSizeMathUserAgentStyleSheet);
    }

    // FIXME: The fullscreen style sheet, once documents have the Fullscreen API.

    if (added)
    {
      BuildDefaultStyle();
    }

    krys_debug_assert(DefaultStyle->Features().IdsInRules.empty());
  }
}
