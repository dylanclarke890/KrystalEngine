#include "Krystal.Web/Style/Values/Types.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesEvaluation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::style::tests
{
  using namespace css::literals;

  namespace
  {
    // Has only `IsZero`, so `IsValueKnownZero` falls back to it.
    struct OnlyIsZero
    {
      bool Zero {false};

      KRYS_NODISCARD bool IsZero() const noexcept
      {
        return Zero;
      }
    };

    struct HasEmpty
    {
      bool Empty {false};

      KRYS_NODISCARD bool IsEmpty() const noexcept
      {
        return Empty;
      }
    };

    constexpr css::NoConversionDataRequiredTag NoConversionData {};
  }

  TEST_CASE("Style Types: conversions through aggregates", "[Style][Types]")
  {
    using CSSSize = css::SpaceSeparatedSize<css::specified::Number<>>;
    using StyleSize = css::SpaceSeparatedSize<css::computed::Number<>>;
    STATIC_CHECK((SameType<StyleType<CSSSize>, StyleSize>));

    auto size =
      ConvertToStyle(CSSSize {css::specified::Number<> {1}, css::specified::Number<> {2}}, NoConversionData);
    CHECK(size.Width() == css::computed::Number<> {1});
    CHECK(size.Height() == css::computed::Number<> {2});

    auto present =
      ConvertToStyle(Maybe<css::specified::Number<>> {css::specified::Number<> {3}}, NoConversionData);
    REQUIRE(present);
    CHECK(*present == css::computed::Number<> {3});
    CHECK_FALSE(ConvertToStyle(Maybe<css::specified::Number<>> {}, NoConversionData));

    auto variant = ConvertToStyle(
      Variant<css::specified::Number<>, css::keywords::Auto> {css::keywords::Auto {}}, NoConversionData);
    CHECK(std::holds_alternative<css::keywords::Auto>(variant));

    auto list =
      ConvertToStyle(css::CommaSeparatedList<css::specified::Number<>> {css::specified::Number<> {1},
                                                                        css::specified::Number<> {2}},
                     NoConversionData);
    REQUIRE(list.size() == 2);
    CHECK(list[1] == css::computed::Number<> {2});

    // Non-converting types pass through.
    CHECK(ConvertToStyle(css::keywords::Auto {}, NoConversionData) == css::keywords::Auto {});
  }

  TEST_CASE("Style Types: blending through aggregates", "[Style][Types]")
  {
    using Size = css::SpaceSeparatedSize<css::computed::Number<>>;
    const Size from {css::computed::Number<> {0}, css::computed::Number<> {10}};
    const Size to {css::computed::Number<> {4}, css::computed::Number<> {20}};

    CHECK(EqualsForBlending(from, from));
    CHECK_FALSE(EqualsForBlending(from, to));
    CHECK(CanBlend(from, to));
    CHECK_FALSE(RequiresInterpolationForAccumulativeIteration(from, to));

    auto blended = Blend(from, to, BlendingContext(0.5));
    CHECK(blended.Width() == css::computed::Number<> {2});
    CHECK(blended.Height() == css::computed::Number<> {15});

    const Maybe<css::computed::Number<>> none;
    const Maybe<css::computed::Number<>> some {css::computed::Number<> {1}};
    CHECK(EqualsForBlending(none, none));
    CHECK_FALSE(CanBlend(none, some));
    CHECK(Blend(some, Maybe<css::computed::Number<>> {css::computed::Number<> {3}}, BlendingContext(0.5))
          == css::computed::Number<> {2});

    using Choice = Variant<css::computed::Number<>, css::computed::Percentage<>>;
    CHECK(CanBlend(Choice {css::computed::Number<> {0}}, Choice {css::computed::Number<> {2}}));
    CHECK_FALSE(CanBlend(Choice {css::computed::Number<> {0}}, Choice {css::computed::Percentage<> {2}}));
    CHECK(
      Blend(Choice {css::computed::Number<> {0}}, Choice {css::computed::Number<> {2}}, BlendingContext(0.5))
      == Choice {css::computed::Number<> {1}});

    const css::CommaSeparatedList<css::computed::Number<>> listFrom {css::computed::Number<> {0},
                                                                     css::computed::Number<> {2}};
    const css::CommaSeparatedList<css::computed::Number<>> listTo {css::computed::Number<> {2},
                                                                   css::computed::Number<> {6}};
    auto blendedList = Blend(listFrom, listTo, BlendingContext(0.5));
    REQUIRE(blendedList.size() == 2);
    CHECK(blendedList[0] == css::computed::Number<> {1});
    CHECK(blendedList[1] == css::computed::Number<> {4});
    CHECK_FALSE(
      CanBlend(listFrom, css::CommaSeparatedList<css::computed::Number<>> {css::computed::Number<> {1}}));

    CHECK(Blend(css::keywords::Auto {}, css::keywords::Auto {}, BlendingContext(0.5))
          == css::keywords::Auto {});
  }

  TEST_CASE("Style Types: zero and empty invokers", "[Style][Types]")
  {
    CHECK(IsValueZero(css::computed::Number<> {0}));
    CHECK_FALSE(IsValueZero(css::computed::Number<> {1}));
    CHECK(IsValueKnownZero(css::computed::Number<> {0}));
    CHECK(IsValueZero(css::SpaceSeparatedSize<css::computed::Number<>> {css::computed::Number<> {0},
                                                                        css::computed::Number<> {0}}));
    CHECK_FALSE(IsValueZero(css::SpaceSeparatedSize<css::computed::Number<>> {css::computed::Number<> {0},
                                                                              css::computed::Number<> {1}}));
    CHECK(IsValueZero(
      Variant<css::computed::Number<>, css::computed::Percentage<>> {css::computed::Percentage<> {0}}));

    // Types with only `IsZero` report it as known zero.
    CHECK(IsValueKnownZero(OnlyIsZero {true}));
    CHECK_FALSE(IsValueKnownZero(OnlyIsZero {false}));

    CHECK(IsValueEmpty(css::SpaceSeparatedSize<css::computed::Number<>> {css::computed::Number<> {0},
                                                                         css::computed::Number<> {1}}));
    CHECK_FALSE(IsValueEmpty(css::SpaceSeparatedSize<css::computed::Number<>> {css::computed::Number<> {2},
                                                                               css::computed::Number<> {1}}));
    CHECK(IsValueKnownEmpty(css::SpaceSeparatedSize<css::computed::Number<>> {css::computed::Number<> {2},
                                                                              css::computed::Number<> {0}}));
    CHECK(IsValueKnownEmpty(HasEmpty {true}));
    CHECK_FALSE(IsValueKnownEmpty(HasEmpty {false}));
  }

  TEST_CASE("Style Types: evaluation through wrappers", "[Style][Types]")
  {
    CHECK(Evaluate<double>(
            Variant<css::computed::Number<>, css::computed::Percentage<>> {css::computed::Number<> {2}})
          == 2.0);
    CHECK(Evaluate<double>(
            Variant<css::computed::Number<>, css::computed::Percentage<>> {css::computed::Percentage<> {50}},
            10.0)
          == 5.0);
  }
}
