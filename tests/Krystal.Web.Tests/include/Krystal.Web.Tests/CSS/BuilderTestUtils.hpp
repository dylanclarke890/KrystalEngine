#pragma once

#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web.Tests/CSS/RuleTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/StylePropertiesTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilder.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/MatchResult.hpp"
#include "Krystal.Web/CSS/Cascade/PropertyCascade.hpp"
#include "Krystal.Web/CSS/CSSOM/StyleProperties.hpp"
#include "Krystal.Web/CSS/Properties/PropertyTraits.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Values/Traits/Serialise.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToComputed.hpp"
#include "Krystal.Web/CSS/Values/Traits/ToSpecified.hpp"
#include "Krystal.Web/DOM/Nodes/HTMLDocument.hpp"
#include <string>

namespace krys::web::css
{
  class ComputedStyle;
}

namespace krys::web
{
  class Element;
}

namespace krys::web::css::tests
{
  /// @brief Fixture for tests that convert parsed CSS values to computed values: a document, a style and its
  /// parent style, and a builder state over them.
  /// @note The state has no current property (only `ComputedStyleBuilder` applies properties), so conversions
  /// that read the property's id, origin or style scope are tested with `Build`.
  struct BuilderFixture
  {
    Ref<HTMLDocument> Document {CreateRef<HTMLDocument>()};
    // Both start with the document's default font (16px), as resolved styles do.
    ComputedStyle ParentStyle {
      ComputedStyle::Clone(*StyleResolver::DefaultStyleForElement(*Document, nullptr))};
    ComputedStyle Style {ComputedStyle::Clone(*StyleResolver::DefaultStyleForElement(*Document, nullptr))};
    RefPtr<const web::Element> Element;
    Maybe<ComputedStyleBuilderPositionTryFallback> PositionTryFallback;
    UniquePtr<ComputationContext> Context;

    BuilderFixture() noexcept
    {
      Reset();
    }

    /// @brief Recreates the builder state, for `element` if given.
    void Reset(const web::Element *element = nullptr) noexcept
    {
      Element = ShareRefPtr(element);
      ResetContext();
    }

    /// @brief Recreates the builder state for the same element and position-try fallback, which clears what
    /// the last conversion marked invalid at computed-value time.
    void ResetContext() noexcept
    {
      Context.reset();
      Context = CreateUnique<ComputationContext>(
        Style, ComputationInputs {.Document = Document,
                                  .ParentStyle = &ParentStyle,
                                  .RootElementStyle = nullptr,
                                  .Element = Element,
                                  .PositionTryFallback = PositionTryFallback});
    }

    /// @brief A parser context with every settings-gated feature the value tests use enabled.
    KRYS_NODISCARD static css::ParserContext ParseContext() noexcept
    {
      auto context = css::tests::DeclarationTestContext();
      return context;
    }

    /// @brief Parses `value` as the value of `property`.
    KRYS_NODISCARD static css::Property Parse(css::PropertyId property, utf8_stringview value) noexcept
    {
      utf8_string declaration {css::ToString(property)};
      declaration += u8": ";
      declaration += value;
      auto properties = css::MutableStyleProperties::Create(css::ParserMode::HTMLStandard);
      css::tests::AddDeclaration(*properties, declaration, ParseContext());
      auto parsed = properties->GetProperty(property);
      krys_assert_msg(parsed, "The value doesn't parse");
      return *parsed;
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
      ComputedStyleBuilder builder {Style,
                                    ComputationInputs {.Document = Document,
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
      ResetContext();
      return css::ToComputed<T>(css::SpecifiedValue<Property>(parsed), *Context);
    }

    /// @brief Converts the first item of the parsed `value` of `Property`, which takes a list, to `T`.
    template <typename T, css::PropertyId Property>
    KRYS_NODISCARD T ConvertFirstItem(utf8_stringview value) noexcept
    {
      auto parsed = Parse(Property, value);
      ResetContext();
      return css::ToComputed<T>(css::SpecifiedValue<Property>(parsed)[0], *Context);
    }

    /// @brief Whether the last conversion made the current property invalid at computed-value time.
    KRYS_NODISCARD bool IsInvalid() const noexcept
    {
      return Context->IsCurrentPropertyInvalidAtComputedValueTime();
    }

    /// @brief Serialises a computed value.
    template <typename T>
    KRYS_NODISCARD std::string Serialised(const T &value) const noexcept
    {
      return css::tests::ToNarrow(css::Serialise(value, Style));
    }
  };
}
