#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"

namespace krys::web
{
  class Element;
}

namespace krys::web::css
{
  class RuleSet;
  class StyleSheetContents;

  /// @brief A user agent style sheet, in the order their rules come in the user agent origin.
  enum class UserAgentSheet : uint8
  {
    /// @brief The HTML sheet, followed by the theme's.
    HTML,
    FormControls,
    Popover,
    SVG,
    MathML,
    MathMLCoreExtras,
    MathMLFontSizeMath,
    /// @brief Rules for documents in quirks mode, kept in a rule set of their own.
    Quirks,
    /// @brief The predefined `@counter-style` rules, which go to the counter style registry.
    CounterStyles,
  };

  consteval UserAgentSheet MaxEnumValue(UserAgentSheet) noexcept
  {
    return UserAgentSheet::CounterStyles;
  }

  /// @brief The user agent origin's rules, shared by every document.
  ///
  /// The HTML, quirks and counter style sheets load first; the others load the first time an element that
  /// needs them is styled. Each load builds the rule sets again with every sheet in `UserAgentSheet` order,
  /// so the order of appearance doesn't depend on which elements a document styles first.
  class UserAgentRules
  {
    KRYS_NON_COPY_MOVABLE(UserAgentRules);

    constexpr static size_t SheetCount = static_cast<size_t>(MaxEnumValue(UserAgentSheet {})) + 1;

  private:
    Array<RefPtr<StyleSheetContents>, SheetCount> _sheets;
    RefPtr<RuleSet> _screenRules;
    RefPtr<RuleSet> _printRules;
    RefPtr<RuleSet> _quirksRules;
    RefPtr<StyleSheetContents> _documentMediaRules;
    uint32 _version {0};

  public:
    UserAgentRules() noexcept;

    ~UserAgentRules() noexcept;

    KRYS_NODISCARD static UserAgentRules &Singleton() noexcept;

    /// @brief The rules for screen media.
    KRYS_NODISCARD const RuleSet &ScreenRules() const noexcept
    {
      return *_screenRules;
    }

    /// @brief The rules for print media.
    KRYS_NODISCARD const RuleSet &PrintRules() const noexcept
    {
      return *_printRules;
    }

    /// @brief The rules that apply in quirks mode, after the others in the order of appearance.
    KRYS_NODISCARD const RuleSet &QuirksRules() const noexcept
    {
      return *_quirksRules;
    }

    /// @brief The `@media` rules whose queries are true for neither screen nor print media in general, such
    /// as `(scripting)`: each document builds a rule set from them with its own media query evaluator.
    KRYS_NODISCARD const StyleSheetContents &DocumentMediaRules() const noexcept
    {
      return *_documentMediaRules;
    }

    /// @brief @p sheet, if it's loaded.
    KRYS_NODISCARD const StyleSheetContents *Sheet(UserAgentSheet sheet) const noexcept
    {
      return _sheets[static_cast<size_t>(sheet)].get();
    }

    /// @brief Changes each time the rule sets are built again.
    KRYS_NODISCARD uint32 Version() const noexcept
    {
      return _version;
    }

    /// @brief Loads the sheets @p element needs, if they aren't yet.
    void LoadSheetsFor(const Element &element) noexcept;

  private:
    /// @brief Parses @p sheet, returning false if it's already loaded.
    bool Load(UserAgentSheet sheet) noexcept;

    void BuildRuleSets() noexcept;
  };
}
