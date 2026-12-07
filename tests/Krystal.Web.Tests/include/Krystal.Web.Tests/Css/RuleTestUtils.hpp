#pragma once

#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/StylePropertiesTestUtils.hpp"
#include "Krystal.Web/Css/Internals/Rules/Rule.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ImmutableStyleProperties.hpp"
#include "Krystal.Web/Css/Modules/Selectors/SelectorParser.hpp"
#include "Krystal.Web/Css/Modules/Selectors/SelectorParserContext.hpp"
#include "Krystal.Web/Css/Modules/Syntax/DescriptorParsing.hpp"
#include "Krystal.Web/Css/Properties/Descriptors.hpp"

namespace krys::web::css::tests
{
  /// @brief Parses `css`, a `;`-separated list of valid descriptors, as `TDescriptors`.
  /// @note Values must not contain `;`.
  template <typename TDescriptors>
  KRYS_NODISCARD TDescriptors ParseDescriptors(utf8_stringview css)
  {
    auto context = DeclarationTestContext();
    TDescriptors descriptors;
    while (!css.empty())
    {
      auto end = css.find(u8';');
      auto declaration = TrimWhitespace(css.substr(0, end));
      if (!declaration.empty())
      {
        auto colon = declaration.find(u8':');
        REQUIRE(colon != utf8_stringview::npos);
        auto name = TrimWhitespace(declaration.substr(0, colon));
        INFO(ToNarrow(name));
        auto id = TDescriptors::Find(name);
        REQUIRE(id != DescriptorId::Invalid);
        REQUIRE(ParseDescriptor(descriptors, id, declaration.substr(colon + 1), context));
        descriptors.Order.push_back(id);
      }

      css = end == utf8_stringview::npos ? utf8_stringview {} : css.substr(end + 1);
    }

    return descriptors;
  }

  /// @brief Parses `css` (see `ParseDeclarations`) into an immutable declaration block, as the parser
  /// creates them.
  KRYS_NODISCARD inline Ref<StyleProperties> ImmutableDeclarations(utf8_stringview css)
  {
    return ParseDeclarations(css)->ImmutableCopyIfNeeded();
  }

  /// @brief Parses `text` as a selector list, which must be valid.
  KRYS_NODISCARD inline SelectorList ParseSelectors(CSSOMStringView text)
  {
    auto list = SelectorParser::ParseSelectorList(text, SelectorParserContext {});
    REQUIRE(list);
    return krys::move(*list);
  }

  /// @brief A style rule with the selectors `selectors` and the declarations `declarations`.
  KRYS_NODISCARD inline Ref<StyleRule> CreateStyleRule(CSSOMStringView selectors,
                                                       utf8_stringview declarations)
  {
    return StyleRule::Create(ImmutableDeclarations(declarations), ParseSelectors(selectors));
  }

  /// @brief The selector text of `list`, as a narrow string.
  KRYS_NODISCARD inline std::string SelectorsText(const SelectorList &list)
  {
    return ToNarrow(list.SelectorsText());
  }
}
