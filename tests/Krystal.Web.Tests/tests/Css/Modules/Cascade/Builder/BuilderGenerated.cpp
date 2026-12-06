#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderGenerated.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Style/BuilderTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderStateInlines.hpp"
#include "Krystal.Web/Css/Modules/Cascade/ComputedStyle/ComputedStyle+InitialInlines.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Values/PrimitiveValue.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+GettersInlines.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyle+SettersInlines.hpp"
#include "Krystal.Web/Style/Values/Primitives/KeywordSerialisation.hpp"

namespace krys::web::style::tests
{
  using css::PropertyId;

  namespace
  {
    /// @brief Applies property values through the generated builder.
    struct BuilderGeneratedFixture : BuilderFixture
    {
      void Apply(PropertyId property, utf8_stringview value) noexcept
      {
        auto parsed = Parse(property, value);
        Apply(property, *parsed, ApplyValueType::Value);
      }

      void Apply(PropertyId property, css::Value &value, ApplyValueType valueType) noexcept
      {
        BuilderGenerated::ApplyProperty(property, *State, value, valueType);
      }

      void ApplyInitial(PropertyId property) noexcept
      {
        auto value = css::PrimitiveValue::Create(css::ValueId::Initial);
        Apply(property, *value, ApplyValueType::Initial);
      }

      void ApplyInherit(PropertyId property) noexcept
      {
        auto value = css::PrimitiveValue::Create(css::ValueId::Inherit);
        Apply(property, *value, ApplyValueType::Inherit);
      }
    };
  }

  TEST_CASE_METHOD(BuilderGeneratedFixture, "BuilderGenerated: values, initial values and inheritance",
                   "[Style][BuilderGenerated]")
  {
    SECTION("A value is converted and set")
    {
      Apply(PropertyId::Opacity, u8"0.5");
      CHECK(Style.Opacity() == css::computed::Opacity {0.5f});
      CHECK(Style.GetFontDescription() == ParentStyle.GetFontDescription());
    }

    SECTION("The initial value")
    {
      Apply(PropertyId::Opacity, u8"0.5");
      ApplyInitial(PropertyId::Opacity);
      CHECK(Style.Opacity() == ComputedStyle::InitialOpacity());
    }

    SECTION("The parent's value")
    {
      ParentStyle.SetOpacity(css::computed::Opacity {0.25f});
      ApplyInherit(PropertyId::Opacity);
      CHECK(Style.Opacity() == css::computed::Opacity {0.25f});
    }

    SECTION("Keywords")
    {
      Apply(PropertyId::Visibility, u8"hidden");
      CHECK(Style.Visibility() == css::computed::Visibility::Hidden);
    }

    SECTION("Fast path inherited properties disallow fast path inheritance")
    {
      CHECK_FALSE(Style.DisallowsFastPathInheritance());
      Apply(PropertyId::Opacity, u8"0.5");
      CHECK_FALSE(Style.DisallowsFastPathInheritance());
      Apply(PropertyId::Visibility, u8"hidden");
      CHECK(Style.DisallowsFastPathInheritance());
    }

    SECTION("The invalid id is ignored")
    {
      auto value = css::PrimitiveValue::Create(css::ValueId::Initial);
      Apply(PropertyId::Invalid, *value, ApplyValueType::Value);
      CHECK(Style.Opacity() == ComputedStyle::InitialOpacity());
    }
  }

  TEST_CASE_METHOD(BuilderGeneratedFixture, "BuilderGenerated: font properties", "[Style][BuilderGenerated]")
  {
    SECTION("Font properties set the font description")
    {
      Apply(PropertyId::FontWeight, u8"bold");
      CHECK(Style.FontWeight() == css::computed::FontWeight {700});
      CHECK(State->FontDirty());
    }

    SECTION("Inherited")
    {
      Apply(PropertyId::FontStyle, u8"italic");
      ParentStyle.SetFontWeight(css::computed::FontWeight {300});
      ApplyInherit(PropertyId::FontWeight);
      CHECK(Style.FontWeight() == css::computed::FontWeight {300});
    }

    SECTION("A system font keyword applies the initial value")
    {
      Apply(PropertyId::FontWeight, u8"bold");
      auto caption = css::PrimitiveValue::Create(css::ValueId::Caption);
      Apply(PropertyId::FontWeight, *caption, ApplyValueType::Value);
      CHECK(Style.FontWeight() == ComputedStyle::InitialFontWeight());
    }
  }

  TEST_CASE_METHOD(BuilderGeneratedFixture, "BuilderGenerated: coordinated value lists",
                   "[Style][BuilderGenerated]")
  {
    SECTION("A list fills the layers")
    {
      Apply(PropertyId::AnimationDuration, u8"1s, 2s");
      const auto &animations = Style.Animations();
      REQUIRE(animations.ComputedLength() == 2);
      CHECK(Serialised(animations[0].GetDuration()) == "1s");
      CHECK(Serialised(animations[1].GetDuration()) == "2s");
    }

    SECTION("A shorter list clears the remaining layers")
    {
      Apply(PropertyId::AnimationDuration, u8"1s, 2s");
      Apply(PropertyId::AnimationDuration, u8"3s");
      const auto &animations = Style.Animations();
      REQUIRE(animations.ComputedLength() == 2);
      CHECK(Serialised(animations[0].GetDuration()) == "3s");
      CHECK_FALSE(animations[1].IsDurationSet());
    }

    SECTION("Initial")
    {
      Apply(PropertyId::AnimationDuration, u8"1s, 2s");
      ApplyInitial(PropertyId::AnimationDuration);
      const auto &animations = Style.Animations();
      CHECK(animations[0].GetDuration() == css::computed::Animation::InitialDuration());
      CHECK_FALSE(animations[1].IsDurationSet());
    }

    SECTION("Inherited")
    {
      // Build the parent's list with a state over the parent style.
      auto parentState =
        CreateUnique<BuilderState>(ParentStyle, BuilderContext {.Document = Document, .ParentStyle = &Style});
      auto parsed = Parse(PropertyId::AnimationDuration, u8"4s, 5s");
      BuilderGenerated::ApplyProperty(PropertyId::AnimationDuration, *parentState, *parsed,
                                      ApplyValueType::Value);

      ApplyInherit(PropertyId::AnimationDuration);
      const auto &animations = Style.Animations();
      REQUIRE(animations.ComputedLength() == 2);
      CHECK(Serialised(animations[0].GetDuration()) == "4s");
      CHECK(Serialised(animations[1].GetDuration()) == "5s");
    }
  }
}
