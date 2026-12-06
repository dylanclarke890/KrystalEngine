#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypes.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesCanonicalization.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesEvaluateCalc.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSymbolReplacement.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesValueVisitation.hpp"
#include "Krystal.Web/Css/Modules/Values/UnitType.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/NoConversionDataRequiredTag.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include <algorithm>

namespace krys::web::css::tests
{
  namespace
  {
    // calc(5em): a length that needs conversion data to resolve.
    Ref<css::specified::calc::Value> CreateEmLengthCalc()
    {
      return css::specified::calc::Value::Create(
        Category::Length, All,
        css::specified::calc::Tree {.Root = css::specified::calc::CreateNumeric(5.0, UnitType::em),
                                    .Type = css::specified::calc::Type::CreateLength(),
                                    .Stage = css::specified::calc::Stage::Specified,
                                    .RequiresConversionData = true});
    }
  }

  TEST_CASE("PrimitiveNumeric(raw values)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    css::specified::Length<> length {10_css_px};
    CHECK(length.IsRaw());
    CHECK_FALSE(length.IsCalc());
    CHECK_FALSE(length.IsEmpty());
    CHECK(length == 10_css_px);
    CHECK_FALSE(length == 10_css_em);
    CHECK(length == LengthRaw<> {LengthUnit::Px, 10.0});
    REQUIRE(length.GetRaw());
    CHECK(length.GetRaw()->Unit == LengthUnit::Px);
    CHECK(length.GetRaw()->Value == 10.0);
    CHECK_FALSE(length.GetCalc());
    CHECK(length.HoldsAlternative<LengthRaw<>>());
    CHECK_FALSE(length.HoldsAlternative<css::specified::Length<>::Calc>());

    CHECK(length.SwitchOn([](const LengthRaw<> &raw) { return raw.Value; },
                          [](const css::specified::Length<>::Calc &) { return -1.0; })
          == 10.0);

    CHECK(css::specified::Number<> {0.0}.IsKnownZero());
    CHECK_FALSE(css::specified::Number<> {0.0}.IsKnownNotZero());
    CHECK(css::specified::Number<> {2.0}.IsKnownNotZero());

    css::specified::Length<> copy = length;
    CHECK(copy == length);
    css::specified::Length<> moved = krys::move(copy);
    CHECK(moved == length);
    copy = moved;
    CHECK(copy == length);
    copy = css::specified::Length<> {3_css_em};
    CHECK(copy == 3_css_em);
  }

  TEST_CASE("PrimitiveNumeric(composite units)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    css::specified::LengthPercentage<> percentage {50_css_percentage};
    CHECK(percentage == 50_css_percentage);
    CHECK(percentage == PercentageRaw<> {50.0});

    css::specified::LengthPercentage<> length {4_css_px};
    CHECK(length == 4_css_px);
    CHECK(length == LengthRaw<> {LengthUnit::Px, 4.0});
    CHECK_FALSE(length == percentage);

    css::specified::AnglePercentage<> angle {90_css_deg};
    CHECK(angle == 90_css_deg);
  }

  TEST_CASE("PrimitiveNumeric(calc values)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    auto value = CreateEmLengthCalc();
    REQUIRE(value->HasOneRef());

    {
      css::specified::Length<> length {css::specified::Length<>::Calc {css::specified::calc::Value::Create(
        value->GetCategory(), value->GetRange(),
        css::specified::calc::Tree {.Root = css::specified::calc::CreateNumeric(5.0, UnitType::em),
                                    .Type = css::specified::calc::Type::CreateLength(),
                                    .Stage = css::specified::calc::Stage::Specified,
                                    .RequiresConversionData = true})}};
      css::specified::Length<> sharing {css::specified::Length<>::Calc {*value}};
      CHECK(sharing.IsCalc());
      CHECK_FALSE(sharing.IsRaw());
      CHECK_FALSE(sharing.IsKnownZero());
      CHECK_FALSE(sharing.GetRaw());
      REQUIRE(sharing.GetCalc());
      CHECK(value->GetRefCount() == 2u);

      // Equal trees compare equal even when they are different values.
      CHECK(sharing == length);
      CHECK_FALSE(sharing == css::specified::Length<> {5_css_em});

      {
        css::specified::Length<> copy = sharing;
        CHECK(value->GetRefCount() == 3u);
        css::specified::Length<> moved = krys::move(copy);
        CHECK(value->GetRefCount() == 3u);
        moved = css::specified::Length<> {1_css_px};
        CHECK(value->GetRefCount() == 2u);
        moved = sharing;
        CHECK(value->GetRefCount() == 3u);
        moved = moved;
        CHECK(value->GetRefCount() == 3u);
      }

      CHECK(value->GetRefCount() == 2u);
      CHECK(RequiresConversionData(sharing));
      CHECK_FALSE(RequiresConversionData(css::specified::Length<> {1_css_px}));
      CHECK(IsUnevaluatedCalc(sharing));
      CHECK_FALSE(IsUnevaluatedCalc(css::specified::Length<> {1_css_px}));
    }

    CHECK(value->HasOneRef());
  }

  TEST_CASE("PrimitiveNumeric(serialisation)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    CHECK(SerialiseForTest(css::specified::Length<> {10_css_px}) == u8"10px");
    CHECK(SerialiseForTest(css::specified::Number<> {2.5}) == u8"2.5");
    CHECK(SerialiseForTest(css::specified::LengthPercentage<> {50_css_percentage}) == u8"50%");
    CHECK(SerialiseForTest(AngleRaw<> {AngleUnit::Turn, 0.5}) == u8"0.5turn");
    CHECK(SerialiseForTest(SerialisableNumber {Limits<double>::infinity(), u8"px"}) == u8"infinity * 1px");
    CHECK(SerialiseForTest(css::specified::Length<> {css::specified::Length<>::Calc {CreateEmLengthCalc()}})
          == u8"calc(5em)");
  }

  TEST_CASE("PrimitiveNumeric(computed style dependencies)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    CHECK(
      CollectComputedStyleDependencies(css::specified::Length<> {1_css_px}).IsComputationallyIndependent());

    auto em = CollectComputedStyleDependencies(css::specified::Length<> {1_css_em});
    CHECK(em.Properties == List<PropertyId> {PropertyId::FontSize});

    auto rlh = CollectComputedStyleDependencies(LengthRaw<> {LengthUnit::Rlh, 1.0});
    CHECK(rlh.RootProperties == List<PropertyId> {PropertyId::FontSize, PropertyId::LineHeight});

    ComputedStyleDependencies dependencies;
    CollectComputedStyleDependencies(dependencies, LengthRaw<> {LengthUnit::Lh, 1.0});
    CollectComputedStyleDependencies(dependencies, LengthRaw<> {LengthUnit::Em, 1.0});
    CHECK(dependencies.Properties == List<PropertyId> {PropertyId::FontSize, PropertyId::LineHeight});

    CHECK(CollectComputedStyleDependencies(LengthRaw<> {LengthUnit::Cqw, 1.0}).ContainerDimensions);
    CHECK(CollectComputedStyleDependencies(LengthRaw<> {LengthUnit::Svh, 1.0}).ViewportDimensions);
    CHECK(CollectComputedStyleDependencies(css::specified::LengthPercentage<> {1_css_em}).Properties
          == List<PropertyId> {PropertyId::FontSize});

    auto calc = CollectComputedStyleDependencies(
      css::specified::Length<> {css::specified::Length<>::Calc {CreateEmLengthCalc()}});
    CHECK(calc.Properties == List<PropertyId> {PropertyId::FontSize});
  }

  TEST_CASE("PrimitiveNumeric(value visitation)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    size_t visited = 0;
    Func<IterationStatus(Value &)> visitor = [&](Value &)
    {
      ++visited;
      return IterationStatus::Continue;
    };

    CHECK(VisitValueChildren(visitor, LengthRaw<> {LengthUnit::Px, 1.0}) == IterationStatus::Continue);
    CHECK(VisitValueChildren(visitor, css::specified::Length<> {1_css_px}) == IterationStatus::Continue);
    CHECK(VisitValueChildren(visitor,
                             css::specified::Length<> {css::specified::Length<>::Calc {CreateEmLengthCalc()}})
          == IterationStatus::Continue);
    CHECK(visited == 0);
  }

  TEST_CASE("PrimitiveNumeric(canonicalisation)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    CHECK(Canonicalize(AngleRaw<> {AngleUnit::Turn, 0.5}) == 180.0);
    CHECK(Canonicalize(TimeRaw<> {TimeUnit::Ms, 1500.0}) == 1.5);
    CHECK(Canonicalize(FrequencyRaw<> {FrequencyUnit::Khz, 2.0}) == 2000.0);
    CHECK(Canonicalize(ResolutionRaw<> {ResolutionUnit::X, 2.0}) == 2.0);
    CHECK(Canonicalize(ResolutionRaw<> {ResolutionUnit::Dppx, 3.0}) == 3.0);
    CHECK(Canonicalize(ResolutionRaw<> {ResolutionUnit::Dpi, 96.0}) == 1.0);
  }

  TEST_CASE("PrimitiveNumeric(symbol replacement)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    SymbolTable symbols {{ValueId::R, UnitType::Number, 128.0}};

    CHECK(ReplaceSymbol(css::specified::Symbol {SymbolRaw {ValueId::R}}, symbols)
          == css::specified::Number<> {128.0});
    CHECK(ReplaceSymbol(css::specified::Number<> {1.0}, symbols) == css::specified::Number<> {1.0});

    using Component = Variant<css::specified::Number<>, css::specified::Symbol>;
    auto replaced = ReplaceSymbol(Component {css::specified::Symbol {SymbolRaw {ValueId::R}}}, symbols);
    CHECK(replaced == css::specified::Number<> {128.0});
  }

  TEST_CASE("PrimitiveNumeric(calc evaluation)", "[CSS][Primitives][PrimitiveNumeric]")
  {
    // calc(1in + 4px) doesn't need conversion data, so it evaluates to a raw value in the canonical unit.
    auto absolute = css::specified::Length<>::Calc {css::specified::calc::Value::Create(
      Category::Length, All,
      css::specified::calc::Tree {
        .Root = css::specified::calc::CreateChild(
          css::specified::calc::Add(css::specified::calc::CreateNumeric(1.0, UnitType::in),
                                    css::specified::calc::CreateNumeric(4.0, UnitType::px)),
          css::specified::calc::Type::CreateLength()),
        .Type = css::specified::calc::Type::CreateLength(),
        .Stage = css::specified::calc::Stage::Specified})};
    CHECK(absolute.Evaluate(Category::Length, NoConversionDataRequiredTag {}) == 100.0);
    CHECK(EvaluateCalc(absolute, NoConversionDataRequiredTag {}, {}) == LengthRaw<> {LengthUnit::Px, 100.0});

    auto evaluated = EvaluateCalcIfNoConversionDataRequired(css::specified::Length<> {absolute}, {});
    CHECK(evaluated == css::specified::Length<> {LengthRaw<> {LengthUnit::Px, 100.0}});

    // calc(5em) needs conversion data, so it stays a calc.
    auto em = css::specified::Length<> {css::specified::Length<>::Calc {CreateEmLengthCalc()}};
    CHECK(EvaluateCalcIfNoConversionDataRequired(em, {}).IsCalc());

    // Symbols are resolved from the table.
    SymbolTable symbols {{ValueId::R, UnitType::Number, 128.0}};
    auto symbol = css::specified::Number<>::Calc {css::specified::calc::Value::Create(
      Category::Number, All,
      css::specified::calc::Tree {.Root = css::specified::calc::CreateChild(css::specified::calc::Symbol {
                                    .Id = ValueId::R, .Unit = UnitType::Number}),
                                  .Type = css::specified::calc::Type::CreateNumber(),
                                  .Stage = css::specified::calc::Stage::Specified})};
    CHECK(EvaluateCalcIfNoConversionDataRequired(css::specified::Number<> {symbol}, symbols)
          == css::specified::Number<> {128.0});
  }

  TEST_CASE("PrimitiveNumericOrKeyword", "[CSS][Primitives][PrimitiveNumeric]")
  {
    using LengthOrAuto = css::specified::PrimitiveNumericOrKeyword<css::specified::Length<>, keywords::Auto>;

    LengthOrAuto automatic {keywords::Auto {}};
    CHECK(automatic.IsKeyword<keywords::Auto>());
    CHECK(automatic.HoldsAlternative<keywords::Auto>());
    CHECK_FALSE(automatic.HoldsAlternative<css::specified::Length<>>());
    CHECK(automatic == keywords::Auto {});
    CHECK_FALSE(automatic.IsRaw());
    CHECK(SerialiseForTest(automatic) == u8"auto");

    LengthOrAuto length {2_css_px};
    CHECK(length.IsRaw());
    CHECK(length.HoldsAlternative<css::specified::Length<>>());
    CHECK(length == 2_css_px);
    CHECK(SerialiseForTest(length) == u8"2px");
    CHECK(length.SwitchOn([](const LengthRaw<> &raw) { return raw.Value; }, [](const auto &) { return -1.0; })
          == 2.0);

    // From the numeric type.
    css::specified::Length<> numeric {7_css_em};
    LengthOrAuto fromNumeric {numeric};
    CHECK(fromNumeric == 7_css_em);
    fromNumeric = keywords::Auto {};
    CHECK(fromNumeric == keywords::Auto {});
    fromNumeric = numeric;
    CHECK(fromNumeric == 7_css_em);

    LengthOrAuto fromVariant {Variant<css::specified::Length<>, keywords::Auto> {keywords::Auto {}}};
    CHECK(fromVariant == automatic);

    // Calc values are shared, not copied.
    auto value = CreateEmLengthCalc();
    {
      LengthOrAuto calc {css::specified::Length<>::Calc {*value}};
      CHECK(calc.IsCalc());
      LengthOrAuto copy = calc;
      CHECK(value->GetRefCount() == 3u);
      CHECK(SerialiseForTest(copy) == u8"calc(5em)");
    }
    CHECK(value->HasOneRef());

    CHECK(MarkableTraits<LengthOrAuto>::IsEmptyValue(MarkableTraits<LengthOrAuto>::EmptyValue()));
    CHECK_FALSE(MarkableTraits<LengthOrAuto>::IsEmptyValue(length));
  }

  TEST_CASE("NumberOrPercentage", "[CSS][Primitives][PrimitiveNumeric]")
  {
    css::specified::NumberOrPercentage<> number {NumberRaw<> {0.5}};
    css::specified::NumberOrPercentage<> percentage {PercentageRaw<> {50.0}};
    CHECK(number.SwitchOn([](const css::specified::Number<> &) { return 1; },
                          [](const css::specified::Percentage<> &) { return 2; })
          == 1);
    CHECK(percentage.SwitchOn([](const css::specified::Number<> &) { return 1; },
                              [](const css::specified::Percentage<> &) { return 2; })
          == 2);
    CHECK_FALSE(number == percentage);
    CHECK(number == css::specified::NumberOrPercentage<> {css::specified::Number<> {0.5}});
    CHECK(SerialiseForTest(percentage) == u8"50%");

    css::specified::NumberOrPercentage<> fromVariant {
      Variant<css::specified::Number<>, css::specified::Percentage<>> {css::specified::Percentage<> {25.0}}};
    CHECK(SerialiseForTest(fromVariant) == u8"25%");

    using Traits = MarkableTraits<css::specified::NumberOrPercentage<>>;
    CHECK(Traits::IsEmptyValue(Traits::EmptyValue()));
    CHECK_FALSE(Traits::IsEmptyValue(number));

    // Percentages resolve to numbers when serialised.
    CHECK(SerialiseForTest(css::specified::NumberOrPercentageResolvedToNumber<> {PercentageRaw<> {50.0}})
          == u8"0.5");
    CHECK(SerialiseForTest(css::specified::NumberOrPercentageResolvedToNumber<> {NumberRaw<> {2.0}})
          == u8"2");

    using ResolvedTraits = MarkableTraits<css::specified::NumberOrPercentageResolvedToNumber<>>;
    CHECK(ResolvedTraits::IsEmptyValue(ResolvedTraits::EmptyValue()));
  }
}
