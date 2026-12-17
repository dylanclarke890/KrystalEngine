#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputedStyleBuilderLonghands.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/BuilderTestUtils.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+SettersInlines.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberSerialisation.hpp"

namespace krys::web::css::tests
{
  using css::PropertyId;

  namespace
  {
    /// @brief Applies property values with ApplyLonghand.
    struct LonghandFixture : BuilderFixture
    {
      void Apply(PropertyId property, utf8_stringview value) noexcept
      {
        Apply(Parse(property, value), ApplyValueType::Value);
      }

      void Apply(const css::Property &property, ApplyValueType valueType) noexcept
      {
        ApplyLonghand(property.Id(), *Context, property, valueType);
      }

      void ApplyInitial(PropertyId property) noexcept
      {
        Apply(css::Property(property, css::GlobalKeyword::Initial), ApplyValueType::Initial);
      }

      void ApplyInherit(PropertyId property) noexcept
      {
        Apply(css::Property(property, css::GlobalKeyword::Inherit), ApplyValueType::Inherit);
      }
    };
  }

  TEST_CASE_METHOD(LonghandFixture, "ApplyLonghand: values, initial values and inheritance",
                   "[Style][ComputedStyleBuilderLonghands]")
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
      CHECK(Style.Opacity() == css::computed::InitialOpacity());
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
      CHECK_FALSE(Style.DisallowsInheritanceFastPath());
      Apply(PropertyId::Opacity, u8"0.5");
      CHECK_FALSE(Style.DisallowsInheritanceFastPath());
      Apply(PropertyId::Visibility, u8"hidden");
      CHECK(Style.DisallowsInheritanceFastPath());
    }

    SECTION("The invalid id is ignored")
    {
      ApplyLonghand(PropertyId::Invalid, *Context,
                    css::Property(PropertyId::Opacity, css::GlobalKeyword::Initial), ApplyValueType::Initial);
      CHECK(Style.Opacity() == css::computed::InitialOpacity());
    }
  }

  TEST_CASE_METHOD(LonghandFixture, "ApplyLonghand: font properties",
                   "[Style][ComputedStyleBuilderLonghands]")
  {
    SECTION("Font properties set the font description")
    {
      Apply(PropertyId::FontWeight, u8"bold");
      CHECK(Style.FontWeight() == css::computed::FontWeight {700});
      CHECK(Context->Font().IsOutOfDate());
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
      Apply(css::Property::CreateSystemFont(PropertyId::FontWeight, css::KeywordId::Caption),
            ApplyValueType::Value);
      CHECK(Style.FontWeight() == css::computed::InitialFontWeight());
    }
  }

  TEST_CASE_METHOD(LonghandFixture, "ApplyLonghand: coordinated value lists",
                   "[Style][ComputedStyleBuilderLonghands]")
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
      auto parentState = CreateUnique<ComputationContext>(
        ParentStyle, ComputationInputs {.Document = Document, .ParentStyle = &Style});
      auto parsed = Parse(PropertyId::AnimationDuration, u8"4s, 5s");
      ApplyLonghand(PropertyId::AnimationDuration, *parentState, parsed, ApplyValueType::Value);

      ApplyInherit(PropertyId::AnimationDuration);
      const auto &animations = Style.Animations();
      REQUIRE(animations.ComputedLength() == 2);
      CHECK(Serialised(animations[0].GetDuration()) == "4s");
      CHECK(Serialised(animations[1].GetDuration()) == "5s");
    }
  }
}
