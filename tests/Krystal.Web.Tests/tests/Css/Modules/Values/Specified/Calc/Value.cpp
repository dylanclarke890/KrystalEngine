#include "Krystal.Web/Css/Modules/Values/Specified/Calc/Value.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/CalcTestUtils.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/Calc/Value.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/NoConversionDataRequiredTag.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ToLengthConversionData.hpp"
#include "Krystal.Web/Css/Modules/Values/NumericCategory.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/Calc/SymbolTable.hpp"
#include "Krystal.Web/Css/Modules/Values/UnitType.hpp"
#include "Krystal.Web/Css/Modules/Viewport/ZoomPrimitives.hpp"

namespace krys::web::css::specified::calc::tests
{
  namespace
  {
    Ref<Value> Create(css::Category category, css::Range range, Child &&root, Type type,
                      bool requiresConversionData = false)
    {
      return Value::Create(category, range,
                           Tree {.Root = krys::move(root),
                                 .Type = type,
                                 .Stage = Stage::Specified,
                                 .RequiresConversionData = requiresConversionData});
    }
  }

  TEST_CASE("Value(DoubleValue)", "[CSS][Calc][Value]")
  {
    auto length =
      Create(css::Category::Length, All,
             CreateChild(Add(Num(1.0, UnitType::in), Num(4.0, UnitType::px)), Type::CreateLength()),
             Type::CreateLength());
    CHECK(length->DoubleValue(NoConversionDataRequiredTag {}) == 100.0);
    CHECK(length->DoubleValue(ToLengthConversionData {}) == 100.0);

    // Results are clamped to the value's range, and failures evaluate to 0.
    auto negative = Create(css::Category::Length, NonNegative, Num(-5.0, UnitType::px), Type::CreateLength());
    CHECK(negative->DoubleValue(NoConversionDataRequiredTag {}) == 0.0);

    auto em = Create(css::Category::Length, All, Num(2.0, UnitType::em), Type::CreateLength(), true);
    CHECK(em->DoubleValue(NoConversionDataRequiredTag {}) == 0.0);

    SymbolTable symbols {{ValueId::Alpha, UnitType::Number, 0.25}};
    auto symbol =
      Create(css::Category::Number, All, CreateChild(Symbol {.Id = ValueId::Alpha, .Unit = UnitType::Number}),
             Type::CreateNumber());
    CHECK(symbol->DoubleValue(NoConversionDataRequiredTag {}, symbols) == 0.25);
  }

  TEST_CASE("Value(ComputeLengthPx)", "[CSS][Calc][Value]")
  {
    auto length = Create(css::Category::Length, All, Num(10.0, UnitType::px), Type::CreateLength());
    CHECK(length->ComputeLengthPx(ToLengthConversionData {}) == 10.0);

    // Absolute lengths are scaled by the conversion data's zoom.
    CHECK(length->ComputeLengthPx(ToLengthConversionData {}.CopyWithAdjustedZoom(2.0f)) == 20.0);
  }

  TEST_CASE("Value(CopySimplified)", "[CSS][Calc][Value]")
  {
    auto length =
      Create(css::Category::Length, All,
             CreateChild(Add(Num(1.0, UnitType::in), Num(4.0, UnitType::px)), Type::CreateLength()),
             Type::CreateLength());
    auto simplified = length->CopySimplified(NoConversionDataRequiredTag {});
    CHECK(simplified.get() != length.get());
    CHECK(simplified->CssText(DefaultSerialisationContext()) == u8"calc(100px)");

    // A value that is already simplified is shared rather than copied.
    auto again = simplified->CopySimplified(NoConversionDataRequiredTag {});
    CHECK(again.get() == simplified.get());

    // Symbols are substituted during simplification.
    SymbolTable symbols {{ValueId::Alpha, UnitType::Number, 0.25}};
    auto symbol =
      Create(css::Category::Number, All, CreateChild(Symbol {.Id = ValueId::Alpha, .Unit = UnitType::Number}),
             Type::CreateNumber());
    CHECK(
      symbol->CopySimplified(NoConversionDataRequiredTag {}, symbols)->CssText(DefaultSerialisationContext())
      == u8"calc(0.25)");
  }

  TEST_CASE("Value(CreateCalculationValue)", "[CSS][Calc][Value]")
  {
    // calc(10deg + 50%) as an <angle-percentage>: the percentage stays unresolved in the style tree.
    auto angle =
      Create(css::Category::AnglePercentage, All,
             CreateChild(Add(Num(10.0, UnitType::deg), Num(50.0, UnitType::Percentage)), Type::CreateAngle()),
             Type::CreateAngle());
    auto calculation = angle->CreateCalculationValue(NoConversionDataRequiredTag {});
    CHECK(calculation->GetCategory() == css::Category::AnglePercentage);
    CHECK(calculation->Evaluate(360.0, style::ZoomNeeded {}) == 190.0);
    CHECK(calculation->Evaluate(0.0, style::ZoomNeeded {}) == 10.0);

    // calc(10px + 50%) as a <length-percentage>: an absolute length needs no conversion data either.
    auto length =
      Create(css::Category::LengthPercentage, All,
             CreateChild(Add(Num(10.0, UnitType::px), Num(50.0, UnitType::Percentage)), Type::CreateLength()),
             Type::CreateLength());
    auto lengthCalculation = length->CreateCalculationValue(NoConversionDataRequiredTag {});
    CHECK(lengthCalculation->Evaluate(200.0, style::ZoomNeeded {}) == 110.0);
  }
}
