// Copyright 2014 The Chromium Authors. All rights reserved.
// Copyright (C) 2016-2025 Apple Inc. All rights reserved.
// Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//    * Redistributions of source code must retain the above copyright
// notice, this list of conditions and the following disclaimer.
//    * Redistributions in binary form must reproduce the above
// copyright notice, this list of conditions and the following disclaimer
// in the documentation and/or other materials provided with the
// distribution.
//    * Neither the name of Google Inc. nor the names of its
// contributors may be used to endorse or promote products derived from
// this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include "Krystal.Web/Css/Syntax/Parser.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Utils/NestingLevelIncrementer.hpp"
#include "Krystal.Web/Css/AnchorPosition/PositionTryRule.hpp"
#include "Krystal.Web/Css/Animations/AnimationsParsing.hpp"
#include "Krystal.Web/Css/Animations/KeyframeRule.hpp"
#include "Krystal.Web/Css/Animations/KeyframesRule.hpp"
#include "Krystal.Web/Css/Cascade/ImportRule.hpp"
#include "Krystal.Web/Css/Conditional/ContainerQueryParser.hpp"
#include "Krystal.Web/Css/Conditional/SupportsParser.hpp"
#include "Krystal.Web/Css/CounterStyles/CounterStyleDescriptors.hpp"
#include "Krystal.Web/Css/CounterStyles/CounterStyleRule.hpp"
#include "Krystal.Web/Css/CounterStyles/CounterStylesParsing.hpp"
#include "Krystal.Web/Css/CSSOM/ImmutableStyleProperties.hpp"
#include "Krystal.Web/Css/CSSOM/MutableStyleProperties.hpp"
#include "Krystal.Web/Css/CSSOM/ParserIdioms.hpp"
#include "Krystal.Web/Css/CSSOM/StyleSheetContents.hpp"
#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/MediaQueries/MediaQueryParser.hpp"
#include "Krystal.Web/Css/Mixins/FunctionRule.hpp"
#include "Krystal.Web/Css/Properties/Descriptors.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertyParsing.hpp"
#include "Krystal.Web/Css/PropertiesValuesApi/CustomPropertySyntax.hpp"
#include "Krystal.Web/Css/Selectors/MutableSelector.hpp"
#include "Krystal.Web/Css/Selectors/SelectorParser.hpp"
#include "Krystal.Web/Css/Selectors/SelectorParserContext.hpp"
#include "Krystal.Web/Css/Syntax/DescriptorParsing.hpp"
#include "Krystal.Web/Css/Syntax/InputStream.hpp"
#include "Krystal.Web/Css/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Values/Computed/NumberConversion.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/Css/Values/Generic/DashedIdentifier.hpp"
#include "Krystal.Web/Css/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordLookup.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/ParserFastPaths.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParser.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Variables/VariableData.hpp"
#include "Krystal.Web/Css/Variables/VariableParser.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/Html/Elements/HTMLElement.hpp"
#include <bitset>

namespace krys::web::css
{
  Parser::~Parser() noexcept = default;

  Parser::Parser(const ParserContext &context, StyleSheetContents *styleSheet) noexcept
      : _context(context), _styleSheet(ShareRefPtr(styleSheet))
  {
  }

  Parser::Parser(const ParserContext &context, CSSOMStringView string, StyleSheetContents *styleSheet,
                 NestedContext nestedContext) noexcept
      : _context(context), _styleSheet(ShareRefPtr(styleSheet))
  {
    InputStream input {string};
    _tokenizer = CreateUnique<Tokenizer>(input);
    std::ignore = _tokenizer->PumpTokenizer();

    // With CSSOM, we might want the parser to start in an already nested state.
    if (nestedContext)
    {
      _ancestorRuleTypeStack.push_back(*nestedContext);
    }
  }

  auto Parser::ParseValue(MutableStyleProperties &declaration, PropertyId property, CSSOMStringView string,
                          IsImportant important, const ParserContext &context) noexcept -> ParseResult
  {
    auto ruleType = context.EnclosingRuleType.value_or(RuleType::Style);

    auto state = PropertyParserState {
      .Context = context,
      .CurrentRule = ruleType,
      .CurrentProperty = property,
      .Important = important,
    };
    if (auto value = ParserFastPaths::MaybeParseValue(property, string, state))
    {
      value->SetImportant(important);
      return declaration.AddParsedProperty(*value) ? ParseResult::Changed : ParseResult::Unchanged;
    }

    Parser parser(context, string);
    parser.ConsumeDeclarationValue(parser.GetTokenizer()->Tokens(), property, important, ruleType);
    if (parser.TopContext().ParsedProperties.empty())
    {
      return ParseResult::Error;
    }
    return declaration.AddParsedProperties(parser.TopContext().ParsedProperties) ? ParseResult::Changed
                                                                                 : ParseResult::Unchanged;
  }

  auto Parser::ParseCustomPropertyValue(MutableStyleProperties &declaration,
                                        const CSSOMStringAtom &propertyName, CSSOMStringView string,
                                        IsImportant important, const ParserContext &context) noexcept
    -> ParseResult
  {
    Parser parser(context, string);

    auto tokens = parser.GetTokenizer()->Tokens();
    tokens.DiscardWhitespace();
    tokens.DiscardTrailingWhitespace();
    parser.ConsumeCustomPropertyValue(tokens, propertyName, important);

    if (parser.TopContext().ParsedProperties.empty())
    {
      return ParseResult::Error;
    }
    return declaration.AddParsedProperties(parser.TopContext().ParsedProperties) ? ParseResult::Changed
                                                                                 : ParseResult::Unchanged;
  }

  namespace
  {
    using SeenProperties = std::bitset<TotalProperties>;

    // Appends the properties to `output` from the last to the first.
    void FilterProperties(IsImportant important, const ParsedPropertyList &input, ParsedPropertyList &output,
                          SeenProperties &seenProperties,
                          HashSet<CSSOMStringAtom> &seenCustomProperties) noexcept
    {
      // Add properties in reverse order so that highest priority definitions are reached first. Duplicate
      // definitions can then be ignored when found.
      for (size_t i = input.size(); i--;)
      {
        const Property &property = input[i];
        if (property.IsImportant() != (important == IsImportant::Yes))
        {
          continue;
        }

        if (property.Id() == PropertyId::Custom)
        {
          const auto &name = property.Get<specified::CustomProperty>().Name;
          if (!seenCustomProperties.insert(name).second)
          {
            continue;
          }
          output.push_back(property);
          continue;
        }

        auto seenPropertyBit = seenProperties[static_cast<size_t>(property.Id()) - FirstProperty];
        if (seenPropertyBit)
        {
          continue;
        }
        seenPropertyBit = true;

        output.push_back(property);
      }
    }

    // Keeps the last definition of each property, with `!important` ones winning.
    ParsedPropertyList DeduplicateProperties(const ParsedPropertyList &properties) noexcept
    {
      SeenProperties seenProperties;
      ParsedPropertyList results;
      HashSet<CSSOMStringAtom> seenCustomProperties;

      // Filled back to front, as upstream fills a list of the same size from its end.
      FilterProperties(IsImportant::Yes, properties, results, seenProperties, seenCustomProperties);
      FilterProperties(IsImportant::No, properties, results, seenProperties, seenCustomProperties);
      std::reverse(results.begin(), results.end());

      return results;
    }

    Ref<ImmutableStyleProperties> CreateStyleProperties(ParsedPropertyList &parsedProperties,
                                                        ParserMode mode) noexcept
    {
      auto results = DeduplicateProperties(parsedProperties);

      auto result = ImmutableStyleProperties::CreateDeduplicating(
        Span<const Property>(results.data(), results.size()), mode);
      parsedProperties.clear();
      return result;
    }

    // ASCII whitespace and the vertical tab, as upstream's `deprecatedIsSpaceOrNewline` for ASCII.
    CSSOMString TrimSpaceOrNewline(CSSOMStringView string) noexcept
    {
      while (!string.empty() && text::IsUnicodeCompatibleASCIIWhitespace(string.front()))
      {
        string.remove_prefix(1);
      }
      while (!string.empty() && text::IsUnicodeCompatibleASCIIWhitespace(string.back()))
      {
        string.remove_suffix(1);
      }
      return CSSOMString(string);
    }
  }

  Ref<ImmutableStyleProperties> Parser::ParseInlineStyleDeclaration(CSSOMStringView string,
                                                                    const Element &element) noexcept
  {
    ParserContext context(element.NodeDocument());
    context.Mode = StrictToParserMode(Is<HTMLElement>(element) && !element.NodeDocument().InQuirksMode());

    Parser parser(context, string);
    parser.ConsumeDeclarationList(parser.GetTokenizer()->Tokens(), RuleType::Style);
    return CreateStyleProperties(parser.TopContext().ParsedProperties, context.Mode);
  }

  bool Parser::ParseDeclarationList(MutableStyleProperties &declaration, CSSOMStringView string,
                                    const ParserContext &context) noexcept
  {
    Parser parser(context, string);
    auto ruleType = context.EnclosingRuleType.value_or(RuleType::Style);
    parser.ConsumeDeclarationList(parser.GetTokenizer()->Tokens(), ruleType);
    if (parser.TopContext().ParsedProperties.empty())
    {
      return false;
    }

    return declaration.AddParsedProperties(DeduplicateProperties(parser.TopContext().ParsedProperties));
  }

  specified::FontFaceDescriptors Parser::ParseFontFaceDescriptors(CSSOMStringView string,
                                                                  const ParserContext &context) noexcept
  {
    Parser parser(context, string);
    return parser.ConsumeDescriptorList<specified::FontFaceDescriptors>(parser.GetTokenizer()->Tokens());
  }

  RefPtr<Rule> Parser::ParseRule(CSSOMStringView string, const ParserContext &context,
                                 StyleSheetContents *styleSheet, AllowedRules allowedRules,
                                 NestedContext nestedContext) noexcept
  {
    Parser parser(context, string, styleSheet, nestedContext);
    TokenRange tokens = parser.GetTokenizer()->Tokens();
    tokens.DiscardWhitespace();
    if (tokens.IsAtEnd())
    {
      return nullptr; // Parse error, empty rule
    }
    RefPtr<Rule> rule;
    if (tokens.Peek().Type() == TokenType::AtKeyword)
    {
      rule = parser.ConsumeAtRule(tokens, allowedRules);
    }
    else
    {
      rule = parser.ConsumeQualifiedRule(tokens, allowedRules);
    }
    if (!rule)
    {
      return nullptr; // Parse error, failed to consume rule
    }
    tokens.DiscardWhitespace();
    if (!tokens.IsAtEnd())
    {
      return nullptr; // Parse error, trailing garbage
    }
    return rule;
  }

  RefPtr<KeyframeRule> Parser::ParseKeyframeRule(CSSOMStringView string,
                                                 const ParserContext &context) noexcept
  {
    auto keyframe = ParseRule(string, context, nullptr, AllowedRules::KeyframeRules);
    return Downcast<KeyframeRule>(krys::move(keyframe));
  }

  RefPtr<NestedDeclarationsRule> Parser::ParseNestedDeclarations(const ParserContext &context,
                                                                 CSSOMStringView string) noexcept
  {
    auto properties = MutableStyleProperties::CreateEmpty();
    if (!ParseDeclarationList(*properties, string, context))
    {
      return nullptr;
    }

    return NestedDeclarationsRule::Create(krys::move(properties));
  }

  void Parser::ParseStyleSheet(CSSOMStringView string, const ParserContext &context,
                               StyleSheetContents &styleSheet) noexcept
  {
    Parser parser(context, string, &styleSheet);
    bool firstRuleValid =
      parser.ConsumeRuleList(parser.GetTokenizer()->Tokens(), RuleList::TopLevel,
                             [&](Ref<Rule> rule)
                             {
                               if (rule->IsCharsetRule())
                               {
                                 return;
                               }
                               if (context.shouldIgnoreImportRules && rule->IsImportRule())
                               {
                                 return;
                               }
                               styleSheet.ParserAppendRule(krys::move(rule));
                             });
    styleSheet.SetHasSyntacticallyValidCSSHeader(firstRuleValid);
    styleSheet.ShrinkToFit();
  }

  bool Parser::SupportsDeclaration(TokenRange &tokens) noexcept
  {
    bool result = false;

    // We create a new nesting context to isolate the parsing of the @supports(...) prelude from declarations
    // before or after. This only concerns the prelude, (the content of the block will also be in its own
    // nesting context but it's not done here (cf consumeRegularRuleList))
    RunInNewNestingContext(
      [&]
      {
        krys_debug_assert(TopContext().ParsedProperties.empty());
        result = ConsumeDeclaration(tokens, RuleType::Style);
      });

    return result;
  }

  namespace
  {
    Parser::AllowedRules ComputeNewAllowedRules(Parser::AllowedRules allowedRules, Rule *rule) noexcept
    {
      using AllowedRules = Parser::AllowedRules;

      if (!rule || allowedRules == AllowedRules::FontFeatureValuesRules
          || allowedRules == AllowedRules::KeyframeRules || allowedRules == AllowedRules::NoRules)
      {
        return allowedRules;
      }

      krys_debug_assert(allowedRules <= AllowedRules::RegularRules);
      if (rule->IsCharsetRule())
      {
        return AllowedRules::LayerStatementRules;
      }
      if (allowedRules <= AllowedRules::LayerStatementRules && rule->IsLayerRule()
          && Downcast<LayerRule>(*rule).IsStatement())
      {
        return AllowedRules::LayerStatementRules;
      }
      if (rule->IsImportRule())
      {
        return AllowedRules::ImportRules;
      }
      if (rule->IsNamespaceRule())
      {
        return AllowedRules::NamespaceRules;
      }
      return AllowedRules::RegularRules;
    }
  }

  template <typename T>
  bool Parser::ConsumeRuleList(TokenRange tokens, RuleList ruleListType,
                               KRYS_NOESCAPE const T &callback) noexcept
  {
    auto allowedRules = AllowedRules::RegularRules;
    switch (ruleListType)
    {
      case RuleList::TopLevel:          allowedRules = AllowedRules::CharsetRules; break;
      case RuleList::Regular:           allowedRules = AllowedRules::RegularRules; break;
      case RuleList::Keyframes:         allowedRules = AllowedRules::KeyframeRules; break;
      case RuleList::FontFeatureValues: allowedRules = AllowedRules::FontFeatureValuesRules; break;
    }

    bool seenRule = false;
    bool firstRuleValid = false;
    while (!tokens.IsAtEnd())
    {
      RefPtr<Rule> rule;
      switch (tokens.Peek().Type())
      {
        case TokenType::Whitespace: tokens.DiscardWhitespace(); continue;
        case TokenType::AtKeyword:  rule = ConsumeAtRule(tokens, allowedRules); break;
        case TokenType::CDO:
        case TokenType::CDC:
          if (ruleListType == RuleList::TopLevel)
          {
            tokens.Discard();
            continue;
          }
          [[fallthrough]];
        default: rule = ConsumeQualifiedRule(tokens, allowedRules); break;
      }
      if (!seenRule)
      {
        seenRule = true;
        firstRuleValid = rule != nullptr;
      }
      if (rule)
      {
        allowedRules = ComputeNewAllowedRules(allowedRules, rule.get());
        callback(ShareRef(*rule));
      }
    }

    return firstRuleValid;
  }

  RefPtr<Rule> Parser::ConsumeAtRule(TokenRange &tokens, AllowedRules allowedRules) noexcept
  {
    krys_debug_assert(tokens.Peek().Type() == TokenType::AtKeyword);
    const CSSOMStringView name = tokens.ConsumeIncludingWhitespace().IdentCodePoints();
    auto preludeStart = tokens;
    while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::OpenCurly
           && tokens.Peek().Type() != TokenType::Semicolon)
    {
      tokens.DiscardComponentValue();
    }

    auto prelude = preludeStart.RangeUntil(tokens);
    AtRuleId id = AtRuleIdFromName(name);

    if (tokens.IsAtEnd() || tokens.Peek().Type() == TokenType::Semicolon)
    {
      tokens.Discard();
      if (allowedRules == AllowedRules::CharsetRules && id == AtRuleId::Charset)
      {
        return ConsumeCharsetRule(prelude);
      }
      if (allowedRules <= AllowedRules::ImportRules && id == AtRuleId::Import)
      {
        return ConsumeImportRule(prelude);
      }
      if (allowedRules <= AllowedRules::NamespaceRules && id == AtRuleId::Namespace)
      {
        return ConsumeNamespaceRule(prelude);
      }
      if (allowedRules <= AllowedRules::RegularRules && id == AtRuleId::Layer)
      {
        return ConsumeLayerRule(prelude, null);
      }
      return nullptr; // Parse error, unrecognised at-rule without block
    }

    TokenRange block = tokens.ConsumeBlock();
    if (allowedRules == AllowedRules::KeyframeRules)
    {
      return nullptr; // Parse error, no at-rules supported inside @keyframes
    }
    if (allowedRules == AllowedRules::NoRules)
    {
      return nullptr;
    }

    if (allowedRules == AllowedRules::ConditionalGroupRules)
    {
      switch (id)
      {
        case AtRuleId::Media:
        case AtRuleId::Supports:
        case AtRuleId::Container: break;
        case AtRuleId::Function:
          if (!IsFunctionNestedContext())
          {
            return nullptr;
          }
          break;
        default: return nullptr;
      }
    }

    switch (id)
    {
      case AtRuleId::Media:             return ConsumeMediaRule(prelude, block);
      case AtRuleId::Supports:          return ConsumeSupportsRule(prelude, block);
      case AtRuleId::FontFace:          return ConsumeFontFaceRule(prelude, block);
      case AtRuleId::FontFeatureValues: return ConsumeFontFeatureValuesRule(prelude, block);
      case AtRuleId::Styleset:
      case AtRuleId::Stylistic:
      case AtRuleId::CharacterVariant:
      case AtRuleId::Swash:
      case AtRuleId::Ornaments:
      case AtRuleId::Annotation:
        return allowedRules == AllowedRules::FontFeatureValuesRules
                 ? ConsumeFontFeatureValuesRuleBlock(id, prelude, block)
                 : nullptr;
      case AtRuleId::FontPaletteValues: return ConsumeFontPaletteValuesRule(prelude, block);
      case AtRuleId::Keyframes:         return ConsumeKeyframesRule(prelude, block);
      case AtRuleId::CounterStyle:      return ConsumeCounterStyleRule(prelude, block);
      case AtRuleId::Layer:             return ConsumeLayerRule(prelude, block);
      case AtRuleId::Container:         return ConsumeContainerRule(prelude, block);
      case AtRuleId::Property:          return ConsumePropertyRule(prelude, block);
      case AtRuleId::Scope:             return ConsumeScopeRule(prelude, block);
      case AtRuleId::StartingStyle:     return ConsumeStartingStyleRule(prelude, block);
      case AtRuleId::PositionTry:       return ConsumePositionTryRule(prelude, block);
      case AtRuleId::Function:          return ConsumeFunctionRule(prelude, block);
      default:                          return nullptr; // Parse error, unrecognised at-rule with block
    }
  }

  // https://drafts.csswg.org/css-syntax/#consume-a-qualified-rule
  RefPtr<Rule> Parser::ConsumeQualifiedRule(TokenRange &tokens, AllowedRules allowedRules) noexcept
  {
    const auto initialRange = tokens;

    auto isNestedStyleRule = [&]
    {
      return HasStyleRuleAncestor() && allowedRules <= AllowedRules::RegularRules;
    };

    auto preludeStart = tokens;

    // Parsing a selector (aka a component value) should stop at the first semicolon (and goes to error
    // recovery) instead of consuming the whole list of declarations (in nested context). At top level (aka
    // non nested context), it's the normal rule list error recovery and we don't need this.
    while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::OpenCurly
           && (!isNestedStyleRule() || tokens.Peek().Type() != TokenType::Semicolon))
    {
      tokens.DiscardComponentValue();
    }

    if (tokens.IsAtEnd())
    {
      return nullptr; // Parse error, EOF instead of qualified rule block
    }

    // See comment above
    if (isNestedStyleRule() && tokens.Peek().Type() == TokenType::Semicolon)
    {
      tokens.Discard();
      return nullptr;
    }

    // https://github.com/w3c/csswg-drafts/issues/9336#issuecomment-1719806755
    if (tokens.Peek().Type() == TokenType::OpenCurly)
    {
      auto rangeCopyForDashedIdent = initialRange;
      auto state = PropertyParserState {.Context = _context};
      auto customProperty = Parse<DashedIdentifier>(rangeCopyForDashedIdent, state);
      // This rule is ambigous with a custom property because it looks like "--ident: ...."
      if (customProperty && rangeCopyForDashedIdent.Peek().Type() == TokenType::Colon)
      {
        if (IsStyleNestedContext())
        {
          // Error, consume until semicolon or end of block.
          while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Semicolon)
          {
            tokens.DiscardComponentValue();
          }
          if (tokens.Peek().Type() == TokenType::Semicolon)
          {
            tokens.Discard();
          }
          return nullptr;
        }
        // Error, consume until end of block.
        std::ignore = tokens.ConsumeBlock();
        return nullptr;
      }
    }

    auto prelude = preludeStart.RangeUntil(tokens);
    TokenRange block = tokens.ConsumeBlock();

    if (allowedRules <= AllowedRules::RegularRules)
    {
      return ConsumeStyleRule(prelude, block);
    }

    if (allowedRules == AllowedRules::KeyframeRules)
    {
      return ConsumeKeyframeStyleRule(prelude, block);
    }

    return nullptr;
  }

  namespace
  {
    // This may still consume tokens if it fails
    Maybe<CSSOMStringAtom> ConsumeStringOrURI(TokenRange &tokens) noexcept
    {
      const Token &token = tokens.Peek();

      if (token.Type() == TokenType::String || token.Type() == TokenType::Url)
      {
        return CSSOMStringAtom(tokens.ConsumeIncludingWhitespace().IdentCodePoints());
      }

      if (token.Type() != TokenType::Function
          || !text::IsASCIICaselessEqual(token.IdentCodePoints(), u8"url"))
      {
        return null;
      }

      TokenRange contents = tokens.ConsumeBlock();
      const Token &uri = contents.ConsumeIncludingWhitespace();
      if (uri.Type() == TokenType::BadString || !contents.IsAtEnd())
      {
        return null;
      }
      // Upstream reads the value of whatever token this is; only a string has one.
      if (uri.Type() != TokenType::String)
      {
        return null;
      }
      return CSSOMStringAtom(uri.IdentCodePoints());
    }

    enum class AllowAnonymous : bool
    {
      No,
      Yes,
    };

    Maybe<CascadeLayerName> ConsumeCascadeLayerName(TokenRange &tokens,
                                                    AllowAnonymous allowAnonymous) noexcept
    {
      CascadeLayerName name;
      if (tokens.IsAtEnd())
      {
        if (allowAnonymous == AllowAnonymous::Yes)
        {
          return name;
        }
        return null;
      }

      while (true)
      {
        auto &nameToken = tokens.Consume();
        if (nameToken.Type() != TokenType::Ident)
        {
          return null;
        }

        // "The CSS-wide keywords are reserved for future use, and cause the rule to be invalid at parse time
        // if
        // used as an <ident> in the <layer-name>." https://drafts.csswg.org/css-cascade-5/#layer-names
        if (IsGlobalKeyword(nameToken.KeywordId()))
        {
          return null;
        }

        name.emplace_back(nameToken.IdentCodePoints());

        if (tokens.Peek().Type() != TokenType::Delim || tokens.Peek().Delimiter() != U'.')
        {
          break;
        }
        tokens.Discard();
      }

      tokens.DiscardWhitespace();
      return name;
    }
  }

  RefPtr<CharsetRule> Parser::ConsumeCharsetRule(TokenRange prelude) noexcept
  {
    const Token &string = prelude.ConsumeIncludingWhitespace();
    if (string.Type() != TokenType::String || !prelude.IsAtEnd())
    {
      return nullptr; // Parse error, expected a single string
    }
    return CharsetRule::Create();
  }

  RefPtr<ImportRule> Parser::ConsumeImportRule(TokenRange prelude) noexcept
  {
    auto uri = ConsumeStringOrURI(prelude);
    if (!uri)
    {
      return nullptr; // Parse error, expected string or URI
    }

    prelude.DiscardWhitespace();

    auto consumeCascadeLayer = [&]() -> Maybe<CascadeLayerName>
    {
      auto &token = prelude.Peek();
      if (token.Type() == TokenType::Function
          && text::IsASCIICaselessEqual(token.IdentCodePoints(), u8"layer"))
      {
        auto savedPreludeForFailure = prelude;
        auto contents = parse_property::ConsumeFunction(prelude);
        auto layerName = ConsumeCascadeLayerName(contents, AllowAnonymous::No);
        if (!layerName || !contents.IsAtEnd())
        {
          prelude = savedPreludeForFailure;
          return null;
        }
        return layerName;
      }
      if (token.Type() == TokenType::Ident && text::IsASCIICaselessEqual(token.IdentCodePoints(), u8"layer"))
      {
        std::ignore = prelude.ConsumeIncludingWhitespace();
        return CascadeLayerName {};
      }
      return null;
    };

    auto consumeSupports = [&]() -> Maybe<ImportRule::SupportsCondition>
    {
      auto &token = prelude.Peek();
      if (token.Type() == TokenType::Function
          && text::IsASCIICaselessEqual(token.IdentCodePoints(), u8"supports"))
      {
        auto arguments = parse_property::ConsumeFunction(prelude);
        auto supported = SupportsParser::SupportsCondition(arguments, *this,
                                                           SupportsParser::ParsingMode::AllowBareDeclaration);
        if (supported == SupportsParser::Invalid)
        {
          return null; // Discard import rule.
        }
        return ImportRule::SupportsCondition {arguments.Serialise(TokenSerialisationMode::Normal),
                                              supported == SupportsParser::Supported};
      }
      return ImportRule::SupportsCondition {};
    };

    auto cascadeLayerName = consumeCascadeLayer();
    auto supports = consumeSupports();
    if (!supports)
    {
      return nullptr; // Discard import rule with incorrect syntax.
    }
    auto mediaQueries = mq::MediaQueryParser::Parse(prelude, _context);

    return ImportRule::Create(CSSOMString(uri->View()), krys::move(mediaQueries),
                              krys::move(cascadeLayerName), krys::move(*supports));
  }

  RefPtr<NamespaceRule> Parser::ConsumeNamespaceRule(TokenRange prelude) noexcept
  {
    CSSOMStringAtom namespacePrefix = null;
    if (prelude.Peek().Type() == TokenType::Ident)
    {
      namespacePrefix = CSSOMStringAtom(prelude.ConsumeIncludingWhitespace().IdentCodePoints());
    }

    auto uri = ConsumeStringOrURI(prelude);
    if (!uri || !prelude.IsAtEnd())
    {
      return nullptr; // Parse error, expected string or URI
    }

    return NamespaceRule::Create(namespacePrefix, *uri);
  }

  Ref<Rule> Parser::CreateNestedDeclarationsRule() noexcept
  {
    auto properties = CreateStyleProperties(TopContext().ParsedProperties, _context.Mode);
    return NestedDeclarationsRule::Create(krys::move(properties));
  }

  List<Ref<Rule>> Parser::ConsumeNestedGroupRules(TokenRange block) noexcept
  {
    NestingLevelIncrementer incrementer {_ruleListNestingLevel};

    constexpr static auto MaximumRuleListNestingLevel = 128u;
    if (_ruleListNestingLevel > MaximumRuleListNestingLevel)
    {
      return {};
    }

    List<Ref<Rule>> rules;
    // Declarations are allowed if there is either a parent style rule or parent scope rule.
    // https://drafts.csswg.org/css-cascade-6/#scoped-declarations
    if (IsStyleNestedContext())
    {
      RunInNewNestingContext(
        [&]
        {
          ConsumeStyleBlock(block, RuleType::Style);

          if (!TopContext().ParsedProperties.empty())
          {
            // This at-rule contains orphan declarations, we attach them to a nested declaration rule.
            rules.push_back(CreateNestedDeclarationsRule());
          }
          rules.insert(rules.end(), TopContext().ParsedRules.begin(), TopContext().ParsedRules.end());
        });
    }
    else if (IsFunctionNestedContext())
    {
      // Only allow <declaration-rule-list> in @function context.
      auto functionRules = ConsumeDeclarationRuleListInNewNestingContext(block, RuleType::Function);
      rules.insert(rules.end(), functionRules.begin(), functionRules.end());
    }
    else
    {
      ConsumeRuleList(block, RuleList::Regular,
                      [&rules](Ref<Rule> &&rule) { rules.push_back(krys::move(rule)); });
    }
    rules.shrink_to_fit();
    return rules;
  }

  RefPtr<MediaRule> Parser::ConsumeMediaRule(TokenRange prelude, TokenRange block) noexcept
  {
    auto rules = ConsumeNestedGroupRules(block);

    return MediaRule::Create(mq::MediaQueryParser::Parse(prelude, _context), krys::move(rules));
  }

  RefPtr<SupportsRule> Parser::ConsumeSupportsRule(TokenRange prelude, TokenRange block) noexcept
  {
    auto supported =
      SupportsParser::SupportsCondition(prelude, *this, SupportsParser::ParsingMode::ForAtRuleSupports);
    if (supported == SupportsParser::Invalid)
    {
      return nullptr; // Parse error, invalid @supports condition
    }

    auto rules = ConsumeNestedGroupRules(block);

    return SupportsRule::Create(TrimSpaceOrNewline(prelude.Serialise(TokenSerialisationMode::Normal)),
                                supported == SupportsParser::Supported, krys::move(rules));
  }

  RefPtr<FontFaceRule> Parser::ConsumeFontFaceRule(TokenRange prelude, TokenRange block) noexcept
  {
    if (!prelude.IsAtEnd())
    {
      return nullptr; // Parse error; @font-face prelude should be empty
    }

    return FontFaceRule::Create(ConsumeDescriptorList<specified::FontFaceDescriptors>(block));
  }

  namespace
  {
    // The associated number represents the maximum number of allowed values for this font-feature-values
    // type. No value means unlimited (for styleset).
    Pair<FontFeatureValuesType, Maybe<uint32>> FontFeatureValuesTypeMappings(AtRuleId id) noexcept
    {
      switch (id)
      {
        case AtRuleId::Styleset:         return {FontFeatureValuesType::Styleset, null};
        case AtRuleId::Stylistic:        return {FontFeatureValuesType::Stylistic, 1u};
        case AtRuleId::CharacterVariant: return {FontFeatureValuesType::CharacterVariant, 2u};
        case AtRuleId::Swash:            return {FontFeatureValuesType::Swash, 1u};
        case AtRuleId::Ornaments:        return {FontFeatureValuesType::Ornaments, 1u};
        case AtRuleId::Annotation:       return {FontFeatureValuesType::Annotation, 1u};
        default:                         krys_debug_assert(false); return {};
      }
    }
  }

  RefPtr<FontFeatureValuesBlockRule>
    Parser::ConsumeFontFeatureValuesRuleBlock(AtRuleId id, TokenRange prelude, TokenRange block) noexcept
  {
    // <feature-value-block> = <font-feature-value-type> { <declaration-list> }
    // <font-feature-value-type> = @stylistic | @historical-forms | @styleset | @character-variant | @swash |
    // @ornaments | @annotation

    // Prelude should be empty.
    if (!prelude.IsAtEnd())
    {
      return nullptr;
    }

    // Block should be present.
    if (block.IsAtEnd())
    {
      return nullptr;
    }

    auto [type, maxValues] = FontFeatureValuesTypeMappings(id);

    auto consumeTag = [this](TokenRange tokens, Maybe<uint32> maxValues) -> Maybe<FontFeatureValuesTag>
    {
      if (tokens.Peek().Type() != TokenType::Ident)
      {
        return null;
      }
      auto name = tokens.ConsumeIncludingWhitespace().IdentCodePoints();
      if (tokens.Consume().Type() != TokenType::Colon)
      {
        return null;
      }
      tokens.DiscardWhitespace();

      auto state = PropertyParserState {.Context = _context};
      List<uint32> values;
      while (!tokens.IsAtEnd())
      {
        auto value = Parse<specified::Integer<NonNegative>>(tokens, state);
        if (!value)
        {
          return null;
        }
        values.push_back(
          static_cast<uint32>(ToComputed(*value, ToLengthConversionData::WithoutElement()).Value));
        if (maxValues && values.size() > *maxValues)
        {
          return null;
        }
      }
      if (values.empty())
      {
        return null;
      }

      return FontFeatureValuesTag {CSSOMString(name), krys::move(values)};
    };

    List<FontFeatureValuesTag> tags;
    while (!block.IsAtEnd())
    {
      switch (block.Peek().Type())
      {
        case TokenType::Whitespace:
        case TokenType::Semicolon:  block.Discard(); break;
        case TokenType::Ident:
        {
          auto declarationStart = block;

          while (!block.IsAtEnd() && block.Peek().Type() != TokenType::Semicolon)
          {
            block.DiscardComponentValue();
          }

          if (auto tag = consumeTag(declarationStart.RangeUntil(block), maxValues))
          {
            tags.push_back(krys::move(*tag));
          }

          break;
        }
        default: // Parse error, unexpected token in declaration list
          while (!block.IsAtEnd() && block.Peek().Type() != TokenType::Semicolon)
          {
            block.DiscardComponentValue();
          }
          break;
      }
    }
    return FontFeatureValuesBlockRule::Create(type, tags);
  }

  RefPtr<FontFeatureValuesRule> Parser::ConsumeFontFeatureValuesRule(TokenRange prelude,
                                                                     TokenRange block) noexcept
  {
    // @font-feature-values <family-name># { <declaration-list> }

    auto fontFamilies = parse_property::ConsumeFontFeatureValuesPreludeFamilyNameList(prelude, _context);
    if (fontFamilies.empty() || !prelude.IsAtEnd())
    {
      return nullptr;
    }

    List<Ref<Rule>> rules;
    ConsumeRuleList(block, RuleList::FontFeatureValues,
                    [&rules](Ref<Rule> &&rule) { rules.push_back(krys::move(rule)); });

    // Convert block rules to value (remove duplicate...etc)
    auto fontFeatureValues = FontFeatureValues::Create();

    for (auto &blockRule : rules)
    {
      if (auto *fontFeatureValuesBlockRule = DynamicDowncast<FontFeatureValuesBlockRule>(blockRule.get()))
      {
        fontFeatureValues->UpdateOrInsertForType(fontFeatureValuesBlockRule->FontFeatureValuesType(),
                                                 fontFeatureValuesBlockRule->Tags());
      }
    }

    return FontFeatureValuesRule::Create(fontFamilies, krys::move(fontFeatureValues));
  }

  RefPtr<FontPaletteValuesRule> Parser::ConsumeFontPaletteValuesRule(TokenRange prelude,
                                                                     TokenRange block) noexcept
  {
    auto state = PropertyParserState {.Context = _context};
    auto name = Parse<DashedIdentifier>(prelude, state);
    if (!name || !prelude.IsAtEnd())
    {
      return nullptr; // Parse error; expected custom ident in @font-palette-values header
    }

    auto descriptors = ConsumeDescriptorList<specified::FontPaletteValuesDescriptors>(block);

    List<CSSOMStringAtom> fontFamilies;
    if (descriptors.FontFamily)
    {
      for (const auto &family : *descriptors.FontFamily)
      {
        fontFamilies.push_back(family.Value);
      }
    }

    Maybe<FontPaletteIndex> basePalette;
    if (descriptors.BasePalette)
    {
      basePalette = krys::SwitchOn(
        *descriptors.BasePalette,
        [](keywords::Light) { return FontPaletteIndex(FontPaletteIndex::Type::Light); },
        [](keywords::Dark) { return FontPaletteIndex(FontPaletteIndex::Type::Dark); },
        [](const specified::Integer<NonNegative> &index)
        {
          return FontPaletteIndex(
            static_cast<uint32>(ToComputed(index, ToLengthConversionData::WithoutElement()).Value));
        });
    }

    List<FontPaletteValues::OverriddenColor> overrideColors;
    if (descriptors.OverrideColors)
    {
      for (const auto &item : descriptors.OverrideColors->Value)
      {
        auto key =
          static_cast<uint32>(ToComputed(item.Index(), ToLengthConversionData::WithoutElement()).Value);
        auto color = item.Color().GetAbsoluteColor();
        if (!color.IsValid())
        {
          continue;
        }

        overrideColors.emplace_back(key, krys::move(color));
      }
    }

    return FontPaletteValuesRule::Create(name->Value, krys::move(fontFamilies), krys::move(basePalette),
                                         krys::move(overrideColors));
  }

  RefPtr<KeyframesRule> Parser::ConsumeKeyframesRule(TokenRange prelude, TokenRange block) noexcept
  {
    // <keyframes-name> = <custom-ident> | <string>, where the <custom-ident> can't be `none`.
    // https://drafts.csswg.org/css-animations/#typedef-keyframes-name
    CSSOMStringAtom name;
    if (prelude.Peek().Type() == TokenType::Ident)
    {
      auto state = PropertyParserState {.Context = _context};
      auto identifier = css::Parse<CustomIdentifierExcluding<keywords::None>>(prelude, state);
      if (!identifier)
      {
        return nullptr;
      }
      name = identifier->Value;
    }
    else if (prelude.Peek().Type() == TokenType::String)
    {
      name = CSSOMStringAtom(prelude.ConsumeIncludingWhitespace().IdentCodePoints());
    }
    else
    {
      return nullptr; // Parse error; expected ident token or string in @keyframes header
    }

    if (!prelude.IsAtEnd())
    {
      return nullptr; // Parse error; expected single non-whitespace token in @keyframes header
    }

    auto keyframeRule = KeyframesRule::Create(name);
    ConsumeRuleList(block, RuleList::Keyframes, [&keyframeRule](Ref<Rule> keyframe)
                    { keyframeRule->ParserAppendKeyframe(Downcast<KeyframeRule>(krys::move(keyframe))); });

    keyframeRule->ShrinkToFit();
    return keyframeRule;
  }

  RefPtr<CounterStyleRule> Parser::ConsumeCounterStyleRule(TokenRange prelude, TokenRange block) noexcept
  {
    auto rangeCopy = prelude;
    auto name = parse_property::ConsumeCounterStyleNameInPrelude(rangeCopy, _context.Mode);
    if (name == null)
    {
      return nullptr;
    }

    auto descriptors =
      CounterStyleDescriptors::Create(name, ConsumeDescriptorList<specified::CounterStyleDescriptors>(block));
    if (!descriptors.IsValid())
    {
      return nullptr;
    }
    return CounterStyleRule::Create(name, krys::move(descriptors));
  }

  RefPtr<PositionTryRule> Parser::ConsumePositionTryRule(TokenRange prelude, TokenRange block) noexcept
  {
    // Prelude should ONLY be a <dashed-ident>.
    auto state = PropertyParserState {.Context = _context};
    auto ruleName = Parse<DashedIdentifier>(prelude, state);
    if (!ruleName)
    {
      return nullptr;
    }
    if (!prelude.IsAtEnd())
    {
      return nullptr;
    }

    auto declarations = ConsumeDeclarationListInNewNestingContext(block, RuleType::PositionTry);
    return PositionTryRule::Create(krys::move(ruleName->Value),
                                   CreateStyleProperties(declarations, _context.Mode));
  }

  RefPtr<FunctionRule> Parser::ConsumeFunctionRule(TokenRange prelude, TokenRange block) noexcept
  {
    // https://drafts.csswg.org/css-mixins/#function-rule
    // <@function> = @function <function-token> <function-parameter>#? ) [ returns <css-type> ]?

    if (prelude.Peek().Type() != TokenType::Function)
    {
      return nullptr;
    }

    auto name = CSSOMStringAtom(prelude.Peek().IdentCodePoints());
    auto parametersRange = parse_property::ConsumeFunction(prelude);

    // <function-parameter>#?
    List<FunctionRule::Parameter> parameters;
    while (!parametersRange.IsAtEnd())
    {
      auto consumeParameter = [&]() -> Maybe<FunctionRule::Parameter>
      {
        // <function-parameter> = <custom-property-name> <css-type>? [ : <default-value> ]?

        auto &nameToken = parametersRange.ConsumeIncludingWhitespace();
        if (nameToken.Type() != TokenType::Ident)
        {
          return null;
        }

        // <custom-property-name>
        auto parameter = FunctionRule::Parameter {CSSOMStringAtom(nameToken.IdentCodePoints()),
                                                  CustomPropertySyntax::Universal(), nullptr};
        if (!IsCustomPropertyName(parameter.Name.View()))
        {
          return null;
        }

        if (parametersRange.IsAtEnd() || parametersRange.Peek().Type() == TokenType::Comma)
        {
          return parameter;
        }

        // <css-type>?
        if (parametersRange.Peek().Type() != TokenType::Colon)
        {
          auto type = CustomPropertySyntax::ConsumeType(parametersRange);
          if (!type)
          {
            return null;
          }
          parameter.Type = *type;
        }

        // [ : <default-value> ]?
        if (parametersRange.Peek().Type() == TokenType::Colon)
        {
          std::ignore = parametersRange.ConsumeIncludingWhitespace();
          // <default-value> = <declaration-value>
          auto defaultRangeStart = parametersRange;
          while (!parametersRange.IsAtEnd() && parametersRange.Peek().Type() != TokenType::Comma)
          {
            if (parametersRange.Peek().Type() == TokenType::Delim
                && parametersRange.Peek().Delimiter() == U'!')
            {
              return null;
            }
            std::ignore = parametersRange.ConsumeIncludingWhitespace();
          }

          auto defaultRange = defaultRangeStart.RangeUntil(parametersRange);

          // "If a default value and a parameter type are both provided, then the default value must parse
          // successfully according to that parameter type's syntax. Otherwise, the @function rule is
          // invalid."
          if (!IsValidCustomPropertyValue(parameter.Type, defaultRange, _context))
          {
            return null;
          }

          parameter.DefaultValue = VariableData::Create(defaultRange);
        }

        if (parametersRange.IsAtEnd() || parametersRange.Peek().Type() == TokenType::Comma)
        {
          return parameter;
        }

        return null;
      };

      auto parameter = consumeParameter();
      if (!parameter)
      {
        return nullptr;
      }
      parameters.push_back(krys::move(*parameter));

      if (parametersRange.Peek().Type() == TokenType::Comma)
      {
        std::ignore = parametersRange.ConsumeIncludingWhitespace();
      }
    }

    auto returnType = CustomPropertySyntax::Universal();

    // [ returns <css-type> ]?
    if (prelude.Peek().Type() == TokenType::Ident
        && text::IsASCIICaselessEqual(prelude.Peek().IdentCodePoints(), u8"returns"))
    {
      std::ignore = prelude.ConsumeIncludingWhitespace();

      auto specifiedReturnType = CustomPropertySyntax::ConsumeType(prelude);
      if (!specifiedReturnType)
      {
        return nullptr;
      }
      returnType = *specifiedReturnType;
    }

    if (!prelude.IsAtEnd())
    {
      return nullptr;
    }

    _ancestorRuleTypeStack.push_back(NestedParserContextType::Function);
    auto functionBody = ConsumeDeclarationRuleListInNewNestingContext(block, RuleType::Function);
    _ancestorRuleTypeStack.pop_back();

    return FunctionRule::Create(name, krys::move(parameters), krys::move(returnType),
                                krys::move(functionBody));
  }

  RefPtr<ScopeRule> Parser::ConsumeScopeRule(TokenRange prelude, TokenRange block) noexcept
  {
    SelectorList scopeStart;
    SelectorList scopeEnd;

    if (!prelude.IsAtEnd())
    {
      auto consumePrelude = [&]
      {
        auto consumeScope = [&](SelectorList &scope, NestedContext ancestorRuleType)
        {
          // Consume the left parenthesis
          if (prelude.Peek().Type() != TokenType::OpenParen)
          {
            return false;
          }
          std::ignore = prelude.ConsumeIncludingWhitespace();

          // Determine the range for the selector list
          auto selectorListRangeStart = prelude;
          while (!prelude.IsAtEnd() && prelude.Peek().Type() != TokenType::CloseParen)
          {
            prelude.DiscardComponentValue();
          }
          auto selectorListRange = selectorListRangeStart.RangeUntil(prelude);

          // Parse the selector list range
          auto mutableSelectorList = ParseMutableSelectorList(
            selectorListRange, SelectorParserContext(_context), _styleSheet.get(), ancestorRuleType,
            IsForgivingSelectorList::No, DisallowPseudoElements::Yes);
          if (mutableSelectorList.empty())
          {
            return false;
          }

          // Consume the right parenthesis
          if (prelude.Peek().Type() != TokenType::CloseParen)
          {
            return false;
          }
          std::ignore = prelude.ConsumeIncludingWhitespace();

          // Return the correctly parsed scope
          scope = SelectorList(krys::move(mutableSelectorList));
          return true;
        };
        auto successScopeStart = consumeScope(scopeStart, LastAncestorRuleType());
        if (successScopeStart && prelude.IsAtEnd())
        {
          return true;
        }
        if (prelude.Peek().Type() != TokenType::Ident)
        {
          return false;
        }
        auto &to = prelude.ConsumeIncludingWhitespace();
        if (!text::IsASCIICaselessEqual(to.IdentCodePoints(), u8"to"))
        {
          return false;
        }
        // scopeEnd is always considered nested, at least by the scopeStart
        if (!consumeScope(scopeEnd, NestedParserContextType::Scope))
        {
          return false;
        }
        if (!prelude.IsAtEnd())
        {
          return false;
        }
        return true;
      };
      if (!consumePrelude())
      {
        return nullptr;
      }
    }

    _ancestorRuleTypeStack.push_back(NestedParserContextType::Scope);
    auto rules = ConsumeNestedGroupRules(block);
    _ancestorRuleTypeStack.pop_back();
    auto rule = ScopeRule::Create(krys::move(scopeStart), krys::move(scopeEnd), krys::move(rules));
    if (_styleSheet)
    {
      rule->SetStyleSheetContents(*_styleSheet);
    }
    return rule;
  }

  RefPtr<StartingStyleRule> Parser::ConsumeStartingStyleRule(TokenRange prelude, TokenRange block) noexcept
  {
    if (!prelude.IsAtEnd())
    {
      return nullptr;
    }

    auto rules = ConsumeNestedGroupRules(block);

    return StartingStyleRule::Create(krys::move(rules));
  }

  RefPtr<LayerRule> Parser::ConsumeLayerRule(TokenRange prelude, Maybe<TokenRange> block) noexcept
  {
    if (!block)
    {
      // List syntax.
      List<CascadeLayerName> nameList;
      while (true)
      {
        auto name = ConsumeCascadeLayerName(prelude, AllowAnonymous::No);
        if (!name)
        {
          return nullptr;
        }
        nameList.push_back(krys::move(*name));

        if (prelude.IsAtEnd())
        {
          break;
        }

        auto &commaToken = prelude.ConsumeIncludingWhitespace();
        if (commaToken.Type() != TokenType::Comma)
        {
          return nullptr;
        }
      }

      return LayerRule::CreateStatement(krys::move(nameList));
    }

    auto name = ConsumeCascadeLayerName(prelude, AllowAnonymous::Yes);
    if (!name)
    {
      return nullptr;
    }

    // No comma separated list when using the block syntax.
    if (!prelude.IsAtEnd())
    {
      return nullptr;
    }

    auto rules = ConsumeNestedGroupRules(*block);

    return LayerRule::CreateBlock(krys::move(*name), krys::move(rules));
  }

  RefPtr<ContainerRule> Parser::ConsumeContainerRule(TokenRange prelude, TokenRange block) noexcept
  {
    if (prelude.IsAtEnd())
    {
      return nullptr;
    }

    auto queries = cq::ContainerQueryParser::ConsumeContainerQueryList(prelude, _context);
    if (!queries)
    {
      return nullptr;
    }

    prelude.DiscardWhitespace();
    if (!prelude.IsAtEnd())
    {
      return nullptr;
    }

    auto rules = ConsumeNestedGroupRules(block);

    return ContainerRule::Create(krys::move(*queries), krys::move(rules));
  }

  RefPtr<PropertyRule> Parser::ConsumePropertyRule(TokenRange prelude, TokenRange block) noexcept
  {
    auto &nameToken = prelude.ConsumeIncludingWhitespace();
    if (nameToken.Type() != TokenType::Ident || !prelude.IsAtEnd())
    {
      return nullptr;
    }

    auto name = CSSOMStringAtom(nameToken.IdentCodePoints());
    if (!IsCustomPropertyName(name.View()))
    {
      return nullptr;
    }

    auto descriptors = ConsumeDescriptorList<specified::PropertyDescriptors>(block);

    // "The inherits descriptor is required for the @property rule to be valid; if it's missing, the @property
    // rule is invalid." https://drafts.css-houdini.org/css-properties-values-api/#inherits-descriptor
    if (!descriptors.Inherits || !descriptors.Syntax)
    {
      return nullptr;
    }

    auto descriptor = PropertyRule::Descriptor {
      .Name = name,
      .Syntax = descriptors.Syntax->ToString(),
      .Inherits = HoldsAlternative<keywords::True>(*descriptors.Inherits),
      .InitialValue =
        descriptors.InitialValue ? RefPtr<const VariableData> {*descriptors.InitialValue} : nullptr,
    };

    // "If the provided string is not a valid syntax string, the descriptor is invalid and must be ignored."
    // https://drafts.css-houdini.org/css-properties-values-api/#the-syntax-descriptor
    auto syntax = CustomPropertySyntax::Parse(descriptor.Syntax);
    if (!syntax)
    {
      return nullptr;
    }

    // "The initial-value descriptor is optional only if the syntax is the universal syntax definition,
    // otherwise the descriptor is required; if it's missing, the entire rule is invalid and must be ignored."
    if (!syntax->IsUniversal())
    {
      if (!descriptor.InitialValue)
      {
        return nullptr;
      }
    }

    auto initialValueIsValid = [&]
    {
      auto tokens = descriptor.InitialValue->TokenRange();
      // A CSS-wide keyword would have nothing to default to.
      if (PropertyParser::ParseGlobalKeyword(tokens))
      {
        return false;
      }
      auto dependencies = CollectCustomPropertyValueDependencies(*syntax, tokens, _context);
      if (!dependencies.IsComputationallyIndependent())
      {
        return false;
      }
      auto containsVariable =
        VariableParser::ContainsValidVariableReferences(descriptor.InitialValue->TokenRange(), _context);
      if (containsVariable)
      {
        return false;
      }
      return true;
    };
    if (descriptor.InitialValue && !initialValueIsValid())
    {
      return nullptr;
    }

    return PropertyRule::Create(krys::move(descriptor));
  }

  RefPtr<KeyframeRule> Parser::ConsumeKeyframeStyleRule(TokenRange prelude, TokenRange block) noexcept
  {
    auto state = PropertyParserState {.Context = _context};
    auto keyList = parse_property::ConsumeKeyframeKeyList(prelude, state);
    if (keyList.empty())
    {
      return nullptr;
    }

    auto declarations = ConsumeDeclarationListInNewNestingContext(block, RuleType::Keyframe);

    return KeyframeRule::Create(Span<const Pair<KeywordId, double>>(keyList.data(), keyList.size()),
                                CreateStyleProperties(declarations, _context.Mode));
  }

  RefPtr<Rule> Parser::ConsumeStyleRule(TokenRange prelude, TokenRange block) noexcept
  {
    auto mutableSelectorList = ParseMutableSelectorList(
      prelude, SelectorParserContext(_context), _styleSheet.get(), LastAncestorRuleType(),
      IsForgivingSelectorList::No, DisallowPseudoElements::No);

    if (mutableSelectorList.empty())
    {
      return nullptr; // Parse error, invalid selector list
    }

    SelectorList selectorList(krys::move(mutableSelectorList));
    krys_debug_assert(!selectorList.IsEmpty());

    RefPtr<Rule> styleRule;

    RunInNewNestingContext(
      [&]
      {
        {
          _ancestorRuleTypeStack.push_back(NestedParserContextType::Style);
          ConsumeStyleBlock(block, RuleType::Style);
          _ancestorRuleTypeStack.pop_back();
        }

        auto nestedRules = krys::move(TopContext().ParsedRules);
        auto properties = CreateStyleProperties(TopContext().ParsedProperties, _context.Mode);

        // We save memory by creating a simple StyleRule instead of a heavier StyleRuleWithNesting when we
        // don't need the CSS Nesting features.
        if (nestedRules.empty() && !selectorList.HasExplicitNestingParent() && !IsStyleNestedContext())
        {
          styleRule = StyleRule::Create(krys::move(properties), krys::move(selectorList));
        }
        else
        {
          styleRule = StyleRuleWithNesting::Create(krys::move(properties), krys::move(selectorList),
                                                   krys::move(nestedRules));
        }
      });

    return styleRule;
  }

  // https://drafts.csswg.org/css-syntax/#consume-block-contents
  // https://drafts.csswg.org/css-syntax/#block-contents
  void Parser::ConsumeBlockContent(TokenRange tokens, RuleType ruleType,
                                   EnumSet<BlockAllowedRule> blockAllowedRules) noexcept
  {
    krys_debug_assert(TopContext().ParsedProperties.empty());
    krys_debug_assert(TopContext().ParsedRules.empty());

    // All the current callers support declarations so the no-declarations case is not implemented.
    krys_debug_assert(blockAllowedRules.contains(BlockAllowedRule::Declarations));

    auto consumeUntilSemicolon = [&]
    {
      while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Semicolon)
      {
        tokens.DiscardComponentValue();
      }
    };

    UniquePtr<ParsedPropertyList> initialDeclarationBlock;
    auto storeDeclarations = [&]
    {
      // We don't wrap the first declaration block, we store it until the end of the style rule.
      // For @function we always use the declaration block.
      if (!initialDeclarationBlock && ruleType != RuleType::Function)
      {
        initialDeclarationBlock = CreateUnique<ParsedPropertyList>();
        std::swap(*initialDeclarationBlock, TopContext().ParsedProperties);
        return;
      }

      // Nothing to wrap
      if (TopContext().ParsedProperties.empty() && !TopContext().FunctionResult)
      {
        return;
      }

      if (ruleType == RuleType::Function)
      {
        TopContext().ParsedRules.push_back(CreateFunctionDeclarationsRule());
        return;
      }

      ParsedPropertyList properties;
      std::swap(properties, TopContext().ParsedProperties);

      auto rule = NestedDeclarationsRule::Create(CreateStyleProperties(properties, _context.Mode));
      TopContext().ParsedRules.emplace_back(krys::move(rule));
    };

    while (!tokens.IsAtEnd())
    {
      const auto initialRange = tokens;

      auto consumeNestedRuleOrInvalidSyntax = [&]
      {
        if (blockAllowedRules.contains(BlockAllowedRule::QualifiedRules))
        {
          krys_debug_assert(IsStyleNestedContext());
          // For block, we try to consume a qualified rule (~= a style rule).
          // This consumes tokens and deals with error recovery
          // in the case of invalid syntax.
          auto rule = ConsumeQualifiedRule(tokens, AllowedRules::RegularRules);
          if (!rule)
          {
            return;
          }
          if (!rule->IsStyleRule())
          {
            return;
          }
          storeDeclarations();
          TopContext().ParsedRules.push_back(ShareRef(*rule));
        }
        else
        {
          // https://drafts.csswg.org/css-syntax/#typedef-declaration-list
          // For declaration list, we consume invalid tokens until next recovery point.
          tokens = initialRange;
          consumeUntilSemicolon();
        }
      };

      switch (tokens.Peek().Type())
      {
        case TokenType::Whitespace:
        case TokenType::Semicolon:  tokens.Discard(); break;
        case TokenType::Ident:
        {
          auto declarationStart = tokens;

          consumeUntilSemicolon();

          auto declarationRange = declarationStart.RangeUntil(tokens);
          auto isValidDeclaration = ruleType == RuleType::Function
                                      ? ConsumeFunctionDeclaration(declarationRange)
                                      : ConsumeDeclaration(declarationRange, ruleType);

          if (!isValidDeclaration)
          {
            // If it's not a valid declaration, we rewind the parser and try to parse it as a nested style
            // rule.
            tokens = initialRange;
            consumeNestedRuleOrInvalidSyntax();
          }
          break;
        }
        case TokenType::AtKeyword:
        {
          if (blockAllowedRules.contains(BlockAllowedRule::AtRules))
          {
            auto allowedRules = ruleType == RuleType::Function ? AllowedRules::ConditionalGroupRules
                                                               : AllowedRules::RegularRules;
            auto rule = ConsumeAtRule(tokens, allowedRules);
            if (!rule)
            {
              break;
            }
            auto lastAncestor = LastAncestorRuleType();
            krys_debug_assert(lastAncestor.has_value());
            // Style rule only support nested group rule.
            if (lastAncestor == NestedParserContextType::Style && !rule->IsGroupRule())
            {
              break;
            }
            storeDeclarations();
            TopContext().ParsedRules.push_back(ShareRef(*rule));
          }
          else
          {
            // Rule will be ignored, but consuming the tokens is necessary.
            [[maybe_unused]] auto rule = ConsumeAtRule(tokens, AllowedRules::NoRules);
            krys_debug_assert(!rule);
          }
          break;
        }
        default: consumeNestedRuleOrInvalidSyntax();
      }
    }

    // Store trailing declarations if any
    storeDeclarations();

    // Restore the initial declaration block
    if (initialDeclarationBlock)
    {
      std::swap(*initialDeclarationBlock, TopContext().ParsedProperties);
    }
  }

  template <typename TDescriptors>
  TDescriptors Parser::ConsumeDescriptorList(TokenRange tokens) noexcept
  {
    // <declaration-list>: only declarations are allowed; at-rules and qualified rules are invalid.
    // https://drafts.csswg.org/css-syntax-3/#typedef-declaration-list
    TDescriptors descriptors;
    while (!tokens.IsAtEnd())
    {
      if (tokens.Peek().Type() == TokenType::Whitespace || tokens.Peek().Type() == TokenType::Semicolon)
      {
        tokens.Discard();
        continue;
      }
      if (tokens.Peek().Type() == TokenType::AtKeyword)
      {
        KRYS_MAYBE_UNUSED auto rule = ConsumeAtRule(tokens, AllowedRules::NoRules);
        krys_debug_assert(!rule);
        continue;
      }

      auto start = tokens;
      while (!tokens.IsAtEnd() && tokens.Peek().Type() != TokenType::Semicolon)
      {
        tokens.DiscardComponentValue();
      }
      auto declaration = start.RangeUntil(tokens);
      if (declaration.Peek().Type() != TokenType::Ident)
      {
        continue;
      }

      auto id = TDescriptors::Find(declaration.ConsumeIncludingWhitespace().IdentCodePoints());
      // Descriptors don't allow `!important`, whose `!` no descriptor's value takes.
      if (id == DescriptorId::Invalid || declaration.Consume().Type() != TokenType::Colon
          || ConsumeTrailingImportantAndWhitespace(declaration) == IsImportant::Yes
          || !ParseDescriptor(descriptors, id, declaration, _context))
      {
        continue;
      }
      descriptors.Order.erase(std::ranges::remove(descriptors.Order, id).begin(), descriptors.Order.end());
      descriptors.Order.push_back(id);
    }
    return descriptors;
  }

  bool Parser::ConsumeFunctionDeclaration(TokenRange tokens) noexcept
  {
    auto &name = tokens.ConsumeIncludingWhitespace();
    if (tokens.Consume().Type() != TokenType::Colon)
    {
      return false;
    }

    tokens.DiscardWhitespace();
    if (ConsumeTrailingImportantAndWhitespace(tokens) == IsImportant::Yes)
    {
      return false;
    }

    auto &context = TopContext();
    if (VariableParser::IsValidVariableName(name))
    {
      auto oldCount = context.ParsedProperties.size();
      ConsumeCustomPropertyValue(tokens, CSSOMStringAtom(name.IdentCodePoints()), IsImportant::No);
      return context.ParsedProperties.size() != oldCount;
    }

    specified::FunctionDescriptors descriptors;
    if (auto id = specified::FunctionDescriptors::Find(name.IdentCodePoints());
        id == DescriptorId::Invalid || !ParseDescriptor(descriptors, id, tokens, _context))
    {
      return false;
    }
    context.FunctionResult = *descriptors.Result;
    context.FunctionResultPosition = context.ParsedProperties.size();
    return true;
  }

  Ref<Rule> Parser::CreateFunctionDeclarationsRule() noexcept
  {
    auto &context = TopContext();
    auto result = krys::move(context.FunctionResult);
    context.FunctionResult = nullptr;

    // Only a custom property's last declaration is kept, so those kept after the result are the distinct
    // ones.
    HashSet<CSSOMStringAtom> namesAfterResult;
    for (auto i = context.FunctionResultPosition; result && i < context.ParsedProperties.size(); ++i)
    {
      namesAfterResult.insert(context.ParsedProperties[i].Get<specified::CustomProperty>().Name);
    }
    context.FunctionResultPosition = 0;

    auto customProperties = CreateStyleProperties(context.ParsedProperties, _context.Mode);
    auto position = customProperties->size() - namesAfterResult.size();
    return FunctionDeclarationsRule::Create(krys::move(customProperties), krys::move(result), position);
  }

  ParsedPropertyList Parser::ConsumeDeclarationListInNewNestingContext(TokenRange tokens,
                                                                       RuleType ruleType) noexcept
  {
    ParsedPropertyList result;
    RunInNewNestingContext(
      [&]
      {
        ConsumeDeclarationList(tokens, ruleType);
        result = krys::move(TopContext().ParsedProperties);
      });
    return result;
  }

  List<Ref<Rule>> Parser::ConsumeDeclarationRuleListInNewNestingContext(TokenRange tokens,
                                                                        RuleType ruleType) noexcept
  {
    List<Ref<Rule>> rules;
    RunInNewNestingContext(
      [&]
      {
        ConsumeDeclarationRuleList(tokens, ruleType);
        rules.insert(rules.end(), TopContext().ParsedRules.begin(), TopContext().ParsedRules.end());
      });
    return rules;
  }

  void Parser::ConsumeDeclarationList(TokenRange tokens, RuleType ruleType) noexcept
  {
    // https://drafts.csswg.org/css-syntax-3/#block-contents
    // <declaration-list>: only declarations are allowed; at-rules and qualified rules are automatically
    // invalid.
    ConsumeBlockContent(tokens, ruleType, BlockAllowedRule::Declarations);
  }

  void Parser::ConsumeDeclarationRuleList(TokenRange tokens, RuleType ruleType) noexcept
  {
    // <declaration-rule-list>: declarations and at-rules are allowed; qualified rules are automatically
    // invalid.
    ConsumeBlockContent(tokens, ruleType, {BlockAllowedRule::Declarations, BlockAllowedRule::AtRules});
  }

  void Parser::ConsumeStyleBlock(TokenRange tokens, RuleType ruleType) noexcept
  {
    // <block-contents>
    ConsumeBlockContent(
      tokens, ruleType,
      {BlockAllowedRule::Declarations, BlockAllowedRule::QualifiedRules, BlockAllowedRule::AtRules});
  }

  IsImportant Parser::ConsumeTrailingImportantAndWhitespace(TokenRange &tokens) noexcept
  {
    tokens.DiscardTrailingWhitespace();
    if (tokens.Size() < 2)
    {
      return IsImportant::No;
    }

    auto removeImportantRange = tokens;
    if (auto &last = removeImportantRange.ConsumeLast();
        last.Type() != TokenType::Ident || !text::IsASCIICaselessEqual(last.IdentCodePoints(), u8"important"))
    {
      return IsImportant::No;
    }

    removeImportantRange.DiscardTrailingWhitespace();
    if (auto &last = removeImportantRange.ConsumeLast();
        last.Type() != TokenType::Delim || last.Delimiter() != U'!')
    {
      return IsImportant::No;
    }

    removeImportantRange.DiscardTrailingWhitespace();
    tokens = removeImportantRange;
    return IsImportant::Yes;
  }

  namespace
  {
    // Check if a CSS rule type does not allow declarations with !important.
    bool RuleDoesNotAllowImportant(RuleType type) noexcept
    {
      return type == RuleType::Keyframe || type == RuleType::PositionTry;
    }
  }

  // https://drafts.csswg.org/css-syntax/#consume-declaration
  bool Parser::ConsumeDeclaration(TokenRange tokens, RuleType ruleType) noexcept
  {
    krys_debug_assert(tokens.Peek().Type() == TokenType::Ident);
    auto &token = tokens.ConsumeIncludingWhitespace();
    auto property = token.PropertyId();
    if (tokens.Consume().Type() != TokenType::Colon)
    {
      return false; // Parse error
    }

    tokens.DiscardWhitespace();

    auto important = ConsumeTrailingImportantAndWhitespace(tokens);
    if (important == IsImportant::Yes && RuleDoesNotAllowImportant(ruleType))
    {
      return false;
    }

    const size_t oldPropertiesCount = TopContext().ParsedProperties.size();
    auto didParseNewProperties = [&]
    {
      return TopContext().ParsedProperties.size() != oldPropertiesCount;
    };

    // Internal properties are only for the user agent's style sheets.
    if (!IsExposed(property) && !(IsInternal(property) && IsUASheetBehavior(_context.Mode)))
    {
      property = PropertyId::Invalid;
    }

    // @position-try doesn't allow custom properties.
    // FIXME: maybe make this logic more elegant?
    if (property == PropertyId::Invalid && VariableParser::IsValidVariableName(token)
        && ruleType != RuleType::PositionTry)
    {
      auto variableName = CSSOMStringAtom(token.IdentCodePoints());
      ConsumeCustomPropertyValue(tokens, variableName, important);
    }

    if (property != PropertyId::Invalid)
    {
      ConsumeDeclarationValue(tokens, property, important, ruleType);
    }

    return didParseNewProperties();
  }

  void Parser::ConsumeCustomPropertyValue(TokenRange tokens, const CSSOMStringAtom &propertyName,
                                          IsImportant important) noexcept
  {
    if (tokens.IsAtEnd())
    {
      TopContext().ParsedProperties.push_back(
        Property(PropertyId::Custom, specified::CustomProperty::CreateEmpty(propertyName), important));
    }
    else if (auto value = VariableParser::ParseDeclarationValue(propertyName, tokens, _context))
    {
      TopContext().ParsedProperties.push_back(Property(PropertyId::Custom, krys::move(*value), important));
    }
  }

  void Parser::ConsumeDeclarationValue(TokenRange tokens, PropertyId property, IsImportant important,
                                       RuleType ruleType) noexcept
  {
    std::ignore = PropertyParser::ParseValue(property, important, tokens, _context,
                                             TopContext().ParsedProperties, ruleType);
  }
}
