#include "Krystal.Web/CSS/Resolution/Rules/UserAgentRules.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/NeverDestroyed.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRegistry.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyleRule.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/CSS/MediaQueries/MediaQueryEvaluator.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSet.hpp"
#include "Krystal.Web/CSS/Resolution/Rules/RuleSetBuilder.hpp"
#include "Krystal.Web/CSS/Syntax/ParserContext.hpp"
#include "Krystal.Web/CSS/UserAgentStyleSheets.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD const mq::MediaQueryEvaluator &UserAgentScreenEvaluator() noexcept
    {
      static NeverDestroyed<const mq::MediaQueryEvaluator> evaluator(u8"screen");
      return evaluator;
    }

    KRYS_NODISCARD const mq::MediaQueryEvaluator &UserAgentPrintEvaluator() noexcept
    {
      static NeverDestroyed<const mq::MediaQueryEvaluator> evaluator(u8"print");
      return evaluator;
    }

    KRYS_NODISCARD CSSOMString UserAgentSheetText(UserAgentSheet sheet) noexcept
    {
      switch (sheet)
      {
        case UserAgentSheet::HTML:
          return CSSOMString(HTMLUserAgentStyleSheet)
                 + CSSOMString(RenderTheme::Singleton().ExtraDefaultStyleSheet());
        case UserAgentSheet::FormControls:       return CSSOMString(HorizontalFormControlsUserAgentStyleSheet);
        case UserAgentSheet::Popover:            return CSSOMString(PopoverUserAgentStyleSheet);
        case UserAgentSheet::SVG:                return CSSOMString(SVGUserAgentStyleSheet);
        case UserAgentSheet::MathML:             return CSSOMString(MathMLUserAgentStyleSheet);
        case UserAgentSheet::MathMLCoreExtras:   return CSSOMString(MathMLCoreExtrasUserAgentStyleSheet);
        case UserAgentSheet::MathMLFontSizeMath: return CSSOMString(MathMLFontSizeMathUserAgentStyleSheet);
        case UserAgentSheet::Quirks:             return CSSOMString(QuirksUserAgentStyleSheet);
        case UserAgentSheet::CounterStyles:      return CSSOMString(CounterStylesUserAgentStyleSheet);
      }
      return {};
    }

    void RegisterUserAgentCounterStyles(const StyleSheetContents &sheet) noexcept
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

    /// @brief Whether @p element is styled by the form controls sheet: a form control (button, fieldset,
    /// input, output, select or textarea), a meter or a progress element.
    KRYS_NODISCARD bool UsesFormControlsSheet(const Element &element) noexcept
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

    KRYS_NODISCARD Ref<RuleSet> BuildUserAgentRuleSet(Span<const StyleSheetContents *const> sheets,
                                                      const mq::MediaQueryEvaluator &evaluator) noexcept
    {
      auto ruleSet = RuleSet::Create();
      {
        RuleSetBuilder builder(*ruleSet, evaluator);
        for (auto *sheet : sheets)
        {
          builder.AddSheet(*sheet);
        }
        (void)builder.Finish();
      }
      return ruleSet;
    }
  }

  UserAgentRules::UserAgentRules() noexcept
  {
    Load(UserAgentSheet::HTML);
    Load(UserAgentSheet::Quirks);
    Load(UserAgentSheet::CounterStyles);
    RegisterUserAgentCounterStyles(*Sheet(UserAgentSheet::CounterStyles));

    const StyleSheetContents *quirks[] {Sheet(UserAgentSheet::Quirks)};
    _quirksRules = BuildUserAgentRuleSet(quirks, UserAgentScreenEvaluator());

    BuildRuleSets();
  }

  UserAgentRules::~UserAgentRules() noexcept = default;

  UserAgentRules &UserAgentRules::Singleton() noexcept
  {
    static MainThreadNeverDestroyed<UserAgentRules> rules;
    return rules;
  }

  bool UserAgentRules::Load(UserAgentSheet sheet) noexcept
  {
    auto &slot = _sheets[static_cast<size_t>(sheet)];
    if (slot)
    {
      return false;
    }
    slot = StyleSheetContents::Create(ParserContext(ParserMode::UASheet));
    slot->ParseString(UserAgentSheetText(sheet));
    return true;
  }

  void UserAgentRules::BuildRuleSets() noexcept
  {
    // The sheets for every media type, in their order of appearance.
    List<const StyleSheetContents *> sheets;
    for (auto sheet :
         {UserAgentSheet::HTML, UserAgentSheet::FormControls, UserAgentSheet::Popover, UserAgentSheet::SVG,
          UserAgentSheet::MathML, UserAgentSheet::MathMLCoreExtras, UserAgentSheet::MathMLFontSizeMath})
    {
      if (auto *contents = Sheet(sheet))
      {
        sheets.push_back(contents);
      }
    }

    _screenRules = BuildUserAgentRuleSet(sheets, UserAgentScreenEvaluator());
    _printRules = BuildUserAgentRuleSet(sheets, UserAgentPrintEvaluator());
    // The user agent sheets don't use ids, so changing an element's id never restyles for them.
    krys_debug_assert(_screenRules->Features().IdsInRules.empty());

    // A top-level `@media` rule whose query is false for both media types may still be true for a document,
    // as its query depends on more than the media type.
    _documentMediaRules = StyleSheetContents::Create(ParserContext(ParserMode::UASheet));
    for (auto *sheet : sheets)
    {
      for (auto &rule : sheet->ChildRules())
      {
        auto *mediaRule = DynamicDowncast<MediaRule>(*rule);
        if (mediaRule && !UserAgentScreenEvaluator().Evaluate(mediaRule->MediaQueries())
            && !UserAgentPrintEvaluator().Evaluate(mediaRule->MediaQueries()))
        {
          _documentMediaRules->ParserAppendRule(mediaRule->Copy());
        }
      }
    }

    ++_version;
  }

  void UserAgentRules::LoadSheetsFor(const Element &element) noexcept
  {
    bool loaded = false;
    if (Is<HTMLElement>(element))
    {
      // FIXME: The switch control style sheet, for checkboxes with the switch attribute, once there are
      // settings (SwitchControlEnabled is off by default).
      if (element.HasAttribute(u8"popover"))
      {
        loaded |= Load(UserAgentSheet::Popover);
      }
      // FIXME: Support vertical writing modes in the other form controls; only sliders have them.
      if (UsesFormControlsSheet(element))
      {
        loaded |= Load(UserAgentSheet::FormControls);
      }
    }
    else if (Is<SVGElement>(element))
    {
      loaded |= Load(UserAgentSheet::SVG);
    }
    else if (Is<MathMLElement>(element))
    {
      loaded |= Load(UserAgentSheet::MathML);
      loaded |= Load(UserAgentSheet::MathMLCoreExtras);
      loaded |= Load(UserAgentSheet::MathMLFontSizeMath);
    }
    // FIXME: The fullscreen style sheet, once documents have the Fullscreen API.

    if (loaded)
    {
      BuildRuleSets();
    }
  }
}
