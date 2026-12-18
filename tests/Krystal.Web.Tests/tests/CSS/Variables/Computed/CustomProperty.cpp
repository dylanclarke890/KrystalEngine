#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/CSS/VariableTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/CSS/Values/Traits/Blend.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <string>

namespace krys::web::css::tests
{
  namespace
  {
    KRYS_NODISCARD std::string Serialised(const css::computed::CustomProperty &property) noexcept
    {
      auto text = property.PropertyValueSerialisation(ComputedStyle::DefaultStyleSingleton());
      return {text.begin(), text.end()};
    }
  }

  TEST_CASE("Custom properties", "[Style][CustomProperty]")
  {
    const CSSOMStringAtom name {u8"--x"};

    auto invalid = css::computed::CustomProperty::CreateForGuaranteedInvalid(name);
    CHECK(invalid->IsGuaranteedInvalid());
    CHECK_FALSE(invalid->IsAnimatable());
    CHECK(Serialised(*invalid).empty());
    CHECK(invalid->Tokens().empty());

    auto tokens =
      css::computed::CustomProperty::CreateForVariableData(name, MakeVariableData(u8"1px  solid"));
    CHECK(tokens->IsVariableData());
    CHECK(tokens->GetName() == name);
    CHECK_FALSE(tokens->IsAnimatable());
    CHECK(Serialised(*tokens) == "1px  solid");
    CHECK(tokens->Tokens().size() == 3);
    CHECK(*tokens
          == *css::computed::CustomProperty::CreateForVariableData(name, MakeVariableData(u8"1px  solid")));
    CHECK_FALSE(*tokens
                == *css::computed::CustomProperty::CreateForVariableData(name, MakeVariableData(u8"2px")));

    auto length = css::computed::CustomProperty::CreateForValue(
      name, css::computed::CustomPropertyValue {css::computed::Length<> {10}});
    CHECK(length->IsValue());
    CHECK(length->IsAnimatable());
    CHECK(Serialised(*length) == "10px");
    // Typed values are tokenized from their serialisation.
    REQUIRE(length->Tokens().size() == 1);
    CHECK(length->Tokens()[0].Type() == css::TokenType::Dimension);

    auto list = css::computed::CustomProperty::CreateForValueList(
      name, css::computed::CustomPropertyValueList {
              .Values = {css::computed::Length<> {1}, css::computed::Length<> {2}},
              .Separator = css::ValueSeparator::Comma});
    CHECK(list->IsValueList());
    CHECK(Serialised(*list) == "1px, 2px");

    CHECK_FALSE(*length == *list);
    CHECK_FALSE(*length
                == *css::computed::CustomProperty::CreateForValue(
                  u8"--y", css::computed::CustomPropertyValue {css::computed::Length<> {10}}));
  }

  TEST_CASE("Custom property maps", "[Style][CustomProperty]")
  {
    auto value = [](float px)
    {
      return css::computed::CustomProperty::CreateForValue(
        u8"--a", css::computed::CustomPropertyValue {css::computed::Length<> {px}});
    };
    auto named = [](const char8_t *name, float px)
    {
      return css::computed::CustomProperty::CreateForValue(
        CSSOMStringAtom {name}, css::computed::CustomPropertyValue {css::computed::Length<> {px}});
    };

    css::computed::CustomPropertyMap root;
    CHECK(root.Size() == 0);
    CHECK(root == css::computed::CustomPropertyMap {});
    CHECK_FALSE(root.MayHaveAnimatableProperties());
    root.Set(u8"--a", value(1));
    root.Set(u8"--b", named(u8"--b", 2));
    CHECK(root.Size() == 2);
    CHECK(root.MayHaveAnimatableProperties());
    REQUIRE(root.Get(u8"--a"));
    CHECK(*root.Get(u8"--a") == *value(1));
    CHECK_FALSE(root.Get(u8"--missing"));

    // A changed copy of the root is a layer over it; overriding a value doesn't change the size.
    auto child = root;
    CHECK(child == root);
    child.Set(u8"--a", value(5));
    CHECK(child.Size() == 2);
    CHECK(*child.Get(u8"--a") == *value(5));
    CHECK(*root.Get(u8"--a") == *value(1));
    CHECK_FALSE(child == root);

    child.Set(u8"--c", named(u8"--c", 3));
    CHECK(child.Size() == 3);

    // Iteration visits each property once, preferring the overriding value.
    uint32 count = 0;
    child.ForEach(
      [&](const CSSOMStringAtom &name, const css::computed::CustomProperty &property)
      {
        ++count;
        if (name == u8"--a")
        {
          CHECK(property == *value(5));
        }
        return IterationStatus::Continue;
      });
    CHECK(count == 3);
    CHECK(child.NameAt(3) == null);
    CHECK_FALSE(child.NameAt(0) == null);

    // Data with equal values under different parents compares equal.
    css::computed::CustomPropertyMap other;
    other.Set(u8"--a", value(5));
    other.Set(u8"--b", named(u8"--b", 2));
    other.Set(u8"--c", named(u8"--c", 3));
    CHECK(other == child);

    // Copies of copies with many properties each stay correct past the layering depth.
    auto deep = root;
    List<css::computed::CustomPropertyMap> kept;
    for (int level = 0; level < 6; ++level)
    {
      for (int i = 0; i < 10; ++i)
      {
        utf8_string text = u8"--p";
        text += static_cast<char8_t>(u8'0' + level);
        text += static_cast<char8_t>(u8'a' + i);
        auto name = CSSOMStringAtom {text};
        deep.Set(name, css::computed::CustomProperty::CreateForValue(
                         name, css::computed::CustomPropertyValue {css::computed::Length<> {float(level)}}));
      }
      // Keeping the last map makes the next change add a layer.
      kept.push_back(deep);
    }
    CHECK(deep.Size() == 62);
    REQUIRE(deep.Get(u8"--p0d"));
    CHECK(*deep.Get(u8"--a") == *value(1));
    uint32 visited = 0;
    deep.ForEach([&](const CSSOMStringAtom &, const css::computed::CustomProperty &)
                 { return ++visited, IterationStatus::Continue; });
    CHECK(visited == 62);
    CHECK(root.Size() == 2);
    CHECK(kept.front().Size() == 12);
  }

  TEST_CASE("Custom property values: blending", "[Style][CustomProperty]")
  {
    using css::computed::CustomPropertyValue;
    using css::computed::CustomPropertyValueList;
    const auto &style = ComputedStyle::DefaultStyleSingleton();
    const css::lerp::Context context {style, style, BlendingContext {0.5}};

    CustomPropertyValue a {css::computed::Length<> {10}};
    CustomPropertyValue b {css::computed::Length<> {20}};
    CHECK(css::CanBlend(a, b));
    CHECK(css::Blend(a, b, context) == CustomPropertyValue {css::computed::Length<> {15}});

    // Values of different types, and of types that don't blend, are discrete.
    CHECK_FALSE(css::CanBlend(a, CustomPropertyValue {css::computed::Number<> {1}}));
    CHECK_FALSE(
      css::CanBlend(CustomPropertyValue {CSSOMString {u8"a"}}, CustomPropertyValue {CSSOMString {u8"b"}}));

    // Lists blend item by item, so they need the same length.
    CustomPropertyValueList one {.Values = {a}, .Separator = css::ValueSeparator::Space};
    CustomPropertyValueList ab {.Values = {a, b}, .Separator = css::ValueSeparator::Space};
    CustomPropertyValueList ba {.Values = {b, a}, .Separator = css::ValueSeparator::Space};
    CHECK_FALSE(css::CanBlend(one, ab));
    CHECK_FALSE(css::CanBlend(CustomPropertyValueList {}, CustomPropertyValueList {}));
    REQUIRE(css::CanBlend(ab, ba));
    auto blended = css::Blend(ab, ba, context);
    REQUIRE(blended.Values.size() == 2uz);
    CHECK(blended.Values[0] == CustomPropertyValue {css::computed::Length<> {15}});
    CHECK(blended.Values[1] == CustomPropertyValue {css::computed::Length<> {15}});

    // Lists of lengths accumulate without interpolating first, unlike single lengths.
    CHECK_FALSE(css::RequiresInterpolationForAccumulativeIteration(ab, ba));
  }
}
