#pragma once

#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web.Tests/Css/RuleTestUtils.hpp"
#include "Krystal.Web.Tests/Css/StylePropertiesTestUtils.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Internals/Resolver.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/Builder.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Cascade/MatchResult.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/Css/Properties/PropertySpecified.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Dom/Nodes/HTMLDocument.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"
#include <string>

namespace krys::web::style::tests
{
  /// @brief Fixture for tests that convert parsed CSS values to computed values: a document, a style and its
  /// parent style, and a builder state over them.
  /// @note The state has no current property (only `Builder` applies properties), so conversions that read
  /// the property's id, origin or style scope are tested with `Build`.
  struct BuilderFixture
  {
    Ref<HTMLDocument> Document {CreateRef<HTMLDocument>()};
    // Both start with the document's default font (16px), as resolved styles do.
    RenderStyle ParentStyle {RenderStyle::Clone(*Resolver::DefaultStyleForElement(*Document, nullptr))};
    RenderStyle Style {RenderStyle::Clone(*Resolver::DefaultStyleForElement(*Document, nullptr))};
    RefPtr<const web::Element> Element;
    Maybe<BuilderPositionTryFallback> PositionTryFallback;
    UniquePtr<BuilderState> State;

    BuilderFixture() noexcept
    {
      Reset();
    }

    /// @brief Recreates the builder state, for `element` if given.
    void Reset(const web::Element *element = nullptr) noexcept
    {
      Element = ShareRefPtr(element);
      ResetState();
    }

    /// @brief Recreates the builder state for the same element and position-try fallback, which clears what
    /// the last conversion marked invalid at computed-value time.
    void ResetState() noexcept
    {
      State.reset();
      State = CreateUnique<BuilderState>(Style, BuilderContext {.Document = Document,
                                                                .ParentStyle = &ParentStyle,
                                                                .RootElementStyle = nullptr,
                                                                .Element = Element,
                                                                .PositionTryFallback = PositionTryFallback});
    }

    /// @brief A parser context with every settings-gated feature the value tests use enabled.
    KRYS_NODISCARD static css::ParserContext ParseContext() noexcept
    {
      auto context = css::tests::DeclarationTestContext();
      context.springTimingFunctionEnabled = true;
      return context;
    }

    /// @brief Parses `value` as the value of `property`.
    KRYS_NODISCARD static Ref<css::Value> Parse(css::PropertyId property, utf8_stringview value) noexcept
    {
      utf8_string declaration {css::ToString(property)};
      declaration += u8": ";
      declaration += value;
      auto properties = css::MutableStyleProperties::Create(css::ParserMode::HTMLStandard);
      css::tests::AddDeclaration(*properties, declaration, ParseContext());
      auto parsed = properties->GetPropertyCSSValue(property);
      krys_assert_msg(parsed, "The value doesn't parse");
      Ref<css::Value> result = krys::move(parsed);
      return result;
    }

    /// @brief Builds the style from `property: value`, declared by the author in `scope`, as the resolver
    /// would: the conversions see the property being applied.
    void Build(css::PropertyId property, utf8_stringview value,
               ScopeOrdinal scope = ScopeOrdinal::Element) noexcept
    {
      utf8_string declaration {css::ToString(property)};
      declaration += u8": ";
      declaration += value;
      auto properties = css::MutableStyleProperties::Create(css::ParserMode::HTMLStandard);
      css::tests::AddDeclaration(*properties, declaration, ParseContext());
      krys_assert_msg(properties->size(), "The value doesn't parse");

      auto matched = MatchResult::Create();
      matched->AuthorDeclarations.push_back(
        MatchedProperties {.Properties = properties->ImmutableCopyIfNeeded(), .StyleScopeOrdinal = scope});
      Builder builder {Style,
                       BuilderContext {.Document = Document,
                                       .ParentStyle = &ParentStyle,
                                       .Element = Element,
                                       .PositionTryFallback = PositionTryFallback},
                       *matched};
      builder.ApplyAllProperties();
    }

    /// @brief Converts the parsed `value` of `Property` to `T`, as the builder applies it.
    template <typename T, css::PropertyId Property>
    KRYS_NODISCARD T Convert(utf8_stringview value) noexcept
    {
      auto parsed = Parse(Property, value);
      ResetState();
      return ConvertSpecified<T>(*State, css::SpecifiedValue<Property>(*parsed));
    }

    /// @brief Converts the first item of the parsed `value` of `Property`, which takes a list, to `T`.
    template <typename T, css::PropertyId Property>
    KRYS_NODISCARD T ConvertFirstItem(utf8_stringview value) noexcept
    {
      auto parsed = Parse(Property, value);
      ResetState();
      return ConvertSpecified<T>(*State, css::SpecifiedValue<Property>(*parsed)[0]);
    }

    /// @brief Whether the last conversion made the current property invalid at computed-value time.
    KRYS_NODISCARD bool IsInvalid() const noexcept
    {
      return State->IsCurrentPropertyInvalidAtComputedValueTime();
    }

    /// @brief Serialises a computed value.
    template <typename T>
    KRYS_NODISCARD std::string Serialised(const T &value) const noexcept
    {
      return css::tests::ToNarrow(Serialise(css::DefaultSerialisationContext(), Style, value));
    }
  };
}
