#include "Krystal.Web/Css/Values/Specified/Calc/CalcType.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Css/Values/Units/NumericKind.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css::specified::calc::tests
{
  TEST_CASE("CalcType(determining types)", "[CSS][Calc][CalcType]")
  {
    CHECK(Type::DetermineType(UnitType::Number) == Type::CreateNumber());
    CHECK(Type::DetermineType(UnitType::Integer) == Type::CreateNumber());
    CHECK(Type::DetermineType(UnitType::px) == Type::CreateLength());
    CHECK(Type::DetermineType(UnitType::cqmax) == Type::CreateLength());
    CHECK(Type::DetermineType(UnitType::turn) == Type::CreateAngle());
    CHECK(Type::DetermineType(UnitType::ms) == Type::CreateTime());
    CHECK(Type::DetermineType(UnitType::khz) == Type::CreateFrequency());
    CHECK(Type::DetermineType(UnitType::x) == Type::CreateResolution());
    CHECK(Type::DetermineType(UnitType::fr) == Type::CreateFlex());
    CHECK(Type::DetermineType(UnitType::Percentage) == Type::CreatePercent());

    CHECK_FALSE(Type::DeterminePercentHint(NumericKind::Length));
    CHECK(*Type::DeterminePercentHint(NumericKind::LengthPercentage) == PercentHint::Length);
    CHECK(*Type::DeterminePercentHint(NumericKind::AnglePercentage) == PercentHint::Angle);
  }

  TEST_CASE("CalcType(adding types)", "[CSS][Calc][CalcType]")
  {
    CHECK(Type::Add(Type::CreateLength(), Type::CreateLength()) == Type::CreateLength());
    CHECK_FALSE(Type::Add(Type::CreateLength(), Type::CreateAngle()));
    CHECK(Type::Add(Type::CreateNumber(), Type::CreateNumber()) == Type::CreateNumber());

    // A percentage added to a length applies the length percent hint.
    auto lengthPercentage = Type::Add(Type::CreateLength(), Type::CreatePercent());
    REQUIRE(lengthPercentage);
    CHECK(lengthPercentage->Length == 1);
    CHECK(lengthPercentage->Percent == 0);
    CHECK(*lengthPercentage->PercentHint == PercentHint::Length);

    // Percent hints must agree.
    auto withAngleHint = Type::Add(Type::CreateAngle(), Type::CreatePercent());
    REQUIRE(withAngleHint);
    CHECK_FALSE(Type::Add(*lengthPercentage, *withAngleHint));
    CHECK_FALSE(Type::Add(Maybe<Type> {}, Type::CreateLength()));
    CHECK(Type::ConsistentType(Type::CreateTime(), Type::CreateTime()) == Type::CreateTime());
  }

  TEST_CASE("CalcType(multiplying and inverting types)", "[CSS][Calc][CalcType]")
  {
    auto area = Type::Multiply(Type::CreateLength(), Type::CreateLength());
    REQUIRE(area);
    CHECK(area->Length == 2);

    auto inverted = Type::Invert(Type::CreateLength());
    CHECK(inverted.Length == -1);
    CHECK(Type::Multiply(Type::CreateLength(), inverted) == Type::CreateNumber());

    // Exponents that would overflow fail instead of wrapping.
    CHECK_FALSE(Type::Multiply(Type {.Length = 100}, Type {.Length = 100}));
    CHECK_FALSE(Type::Multiply(Type {.Length = -100}, Type {.Length = -100}));
    CHECK(Type::Multiply(Type {.Length = 127}, Type {}) == Type {.Length = 127});
  }

  TEST_CASE("CalcType(making types consistent)", "[CSS][Calc][CalcType]")
  {
    Type hinted = Type::CreateLength();
    hinted.ApplyPercentHint(PercentHint::Length);

    auto consistent = Type::MadeConsistent(Type::CreateNumber(), hinted);
    REQUIRE(consistent);
    CHECK(*consistent->PercentHint == PercentHint::Length);

    Type angleHinted = Type::CreateAngle();
    angleHinted.ApplyPercentHint(PercentHint::Angle);
    CHECK_FALSE(Type::MadeConsistent(hinted, angleHinted));

    CHECK(TransformType<OutputTransform::None>(Type::CreateFlex()) == Type::CreateFlex());
    CHECK(TransformType<OutputTransform::AngleMadeConsistent>(hinted).value().Angle == 1);
    CHECK_FALSE(TransformType<OutputTransform::NumberMadeConsistent>(Maybe<Type> {}));

    CHECK(MergeTypes<MergePolicy::Same>(Type::CreateTime(), Type::CreateTime()) == Type::CreateTime());
    CHECK_FALSE(MergeTypes<MergePolicy::Same>(Type::CreateTime(), Type::CreateLength()));
    CHECK(MergeTypes<MergePolicy::Consistent>(Type::CreateLength(), Type::CreatePercent()));
    CHECK_FALSE(MergeTypes<MergePolicy::Consistent>(Maybe<Type> {Type::CreateLength()}, Maybe<Type> {}));
  }

  TEST_CASE("CalcType(percent hints)", "[CSS][Calc][CalcType]")
  {
    Type type = Type::CreatePercent();
    type.ApplyPercentHint(PercentHint::Angle);
    CHECK(type.Angle == 1);
    CHECK(type.Percent == 0);
    CHECK(*type.PercentHint == PercentHint::Angle);
    CHECK(type[PercentHint::Angle] == 1);
    CHECK(type[BaseType::Angle] == 1);
  }

  TEST_CASE("CalcType(matching kinds)", "[CSS][Calc][CalcType]")
  {
    CHECK(Type::CreateNumber().Matches(NumericKind::Number));
    CHECK(Type::CreateNumber().Matches(NumericKind::Integer));
    CHECK(Type::CreateLength().Matches(NumericKind::Length));
    CHECK_FALSE(Type::CreateLength().Matches(NumericKind::Angle));
    CHECK(Type::CreateLength().Matches(NumericKind::LengthPercentage));
    CHECK(Type::CreatePercent().Matches(NumericKind::LengthPercentage));
    CHECK_FALSE(Type::CreateAngle().Matches(NumericKind::LengthPercentage));

    Type hinted = Type::CreateLength();
    hinted.ApplyPercentHint(PercentHint::Length);
    CHECK_FALSE(hinted.Matches(NumericKind::Length));
    CHECK(hinted.Matches(NumericKind::LengthPercentage));

    CHECK(ValidateType<AllowedTypes::Any>(Type::CreateLength()));
    CHECK(ValidateType<AllowedTypes::Number>(Type::CreateNumber()));
    CHECK_FALSE(ValidateType<AllowedTypes::Number>(Type::CreateLength()));
    CHECK(ValidateType<AllowedTypes::NumberOrAngle>(Type::CreateAngle()));
  }

  TEST_CASE("CalcType(calculation kind)", "[CSS][Calc][CalcType]")
  {
    CHECK(Type::CreateNumber().CalculationKind() == NumericKind::Number);
    CHECK(Type::CreateLength().CalculationKind() == NumericKind::Length);
    CHECK(Type::CreatePercent().CalculationKind() == NumericKind::Percentage);
    CHECK(Type::CreateResolution().CalculationKind() == NumericKind::Resolution);

    Type hinted = Type::CreateAngle();
    hinted.ApplyPercentHint(PercentHint::Angle);
    CHECK(hinted.CalculationKind() == NumericKind::AnglePercentage);

    CHECK_FALSE(Type {.Length = 2}.CalculationKind());
    CHECK_FALSE(Type {.Length = 1, .Time = 1}.CalculationKind());
  }
}
