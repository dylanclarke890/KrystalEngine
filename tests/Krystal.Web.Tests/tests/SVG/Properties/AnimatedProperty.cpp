#include "Krystal.Web/SVG/Properties/AnimatedProperty.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/TestSVGElement.hpp"
#include "Krystal.Web/SVG/Properties/AnimatedPropertyImpl.hpp"

namespace krys::web::svg::tests
{
  using css::tests::ResolverFixture;

  TEST_CASE("AnimatedProperty: primitives", "[SVG][AnimatedProperty]")
  {
    auto document = ResolverFixture::Parse(u8"<svg></svg>");
    auto element = CreateTestSVGElement(*document);

    auto &number = element->Number;
    CHECK(number->IsAttached());
    CHECK(number->ContextElement() == element.get());
    CHECK(number->BaseVal() == 1.5f);
    CHECK(number->AnimVal() == 1.5f);
    CHECK(number->CurrentValue() == 1.5f);
    CHECK_FALSE(number->IsAnimating());

    // Parsing an attribute sets the base value without committing it.
    number->SetBaseValInternal(2);
    CHECK_FALSE(number->IsDirty());
    CHECK(number->AnimVal() == 2);

    // The DOM's change is committed to the element, which marks the property dirty.
    REQUIRE_FALSE(number->SetBaseVal(3).HasException());
    CHECK(number->IsDirty());
    CHECK(number->Synchronize() == DOMString(u8"3"));
    CHECK_FALSE(number->IsDirty());
    CHECK(number->BaseValAsString() == u8"3");

    auto &boolean = element->Boolean;
    CHECK_FALSE(boolean->BaseVal());
    REQUIRE_FALSE(boolean->SetBaseVal(true).HasException());
    CHECK(boolean->Synchronize() == DOMString(u8"true"));

    auto &integer = element->Integer;
    CHECK(integer->BaseValAsString() == u8"7");

    auto &string = element->String;
    CHECK(string->BaseVal().empty());
    REQUIRE_FALSE(string->SetBaseVal(u8"#target").HasException());
    CHECK(string->Synchronize() == DOMString(u8"#target"));

    // Detached from its element, a change goes nowhere.
    number->Detach();
    CHECK_FALSE(number->IsAttached());
    REQUIRE_FALSE(number->SetBaseVal(4).HasException());
    CHECK_FALSE(number->IsDirty());
  }

  TEST_CASE("AnimatedProperty: values", "[SVG][AnimatedProperty]")
  {
    auto document = ResolverFixture::Parse(u8"<svg></svg>");
    auto element = CreateTestSVGElement(*document);

    auto &length = element->Dx;
    CHECK(length->BaseVal()->Value().Direction() == svg::LengthDirection::Horizontal);
    CHECK(length->BaseVal()->ContextElement() == element.get());
    CHECK(length->BaseVal()->IsAttached());

    // The animated value is a read-only copy that follows the base value.
    const auto &animVal = length->AnimVal();
    REQUIRE(animVal);
    CHECK(animVal->IsReadOnly());
    CHECK(animVal->SetValueAsString(u8"1px").GetException().Code()
          == ExceptionCode::NoModificationAllowedError);

    REQUIRE_FALSE(length->BaseVal()->SetValueAsString(u8"10px").HasException());
    CHECK(animVal->ValueAsString() == u8"10px");
    CHECK(length->CurrentValue().ToString() == u8"10px");
    CHECK(length->IsDirty());
    CHECK(length->Synchronize() == DOMString(u8"10px"));

    length->SetBaseValInternal(svg::Length(svg::LengthDirection::Horizontal, u8"5%"));
    CHECK(animVal->ValueAsString() == u8"5%");
    CHECK_FALSE(length->IsDirty());

    auto &rectValue = element->ViewBox;
    REQUIRE_FALSE(rectValue->BaseVal()->SetWidth(20).HasException());
    CHECK(rectValue->BaseValAsString() == u8"0 0 20 0");
    CHECK(rectValue->AnimVal()->Width() == 20);

    auto &angle = element->OrientAngle;
    REQUIRE_FALSE(angle->BaseVal()->SetValueAsString(u8"90deg").HasException());
    CHECK(angle->Synchronize() == DOMString(u8"90deg"));

    auto &preserveAspectRatio = element->PreserveAspectRatio;
    REQUIRE_FALSE(preserveAspectRatio->BaseVal()
                    ->SetAlign(SVGPreserveAspectRatio::SVG_PRESERVEASPECTRATIO_XMINYMIN)
                    .HasException());
    CHECK(preserveAspectRatio->BaseValAsString() == u8"xMinYMin meet");
  }

  TEST_CASE("AnimatedProperty: lists", "[SVG][AnimatedProperty]")
  {
    auto document = ResolverFixture::Parse(u8"<svg></svg>");
    auto element = CreateTestSVGElement(*document);

    auto &lengths = element->Lengths;
    CHECK(lengths->BaseVal()->Direction() == svg::LengthDirection::Vertical);
    REQUIRE(lengths->BaseVal()->Parse(u8"1px 2px"));

    const auto &animVal = lengths->AnimVal();
    REQUIRE(animVal);
    CHECK(animVal->ValueAsString() == u8"1px 2px");
    CHECK(animVal->Direction() == svg::LengthDirection::Vertical);
    CHECK(animVal->Clear().GetException().Code() == ExceptionCode::NoModificationAllowedError);

    // A change to an item of the base value reaches the animated value and the element.
    REQUIRE_FALSE(lengths->BaseVal()->Items()[1]->SetValueAsString(u8"3em").HasException());
    CHECK(animVal->ValueAsString() == u8"1px 3em");
    CHECK(animVal->Items()[1]->IsReadOnly());
    CHECK(lengths->IsDirty());
    CHECK(lengths->Synchronize() == DOMString(u8"1px 3em"));
    CHECK(&lengths->CurrentValue() == lengths->BaseVal().get());

    auto &numbers = element->Numbers;
    REQUIRE_FALSE(numbers->BaseVal()->AppendItem(SVGNumber::Create(4)).HasException());
    CHECK(numbers->AnimVal()->ValueAsString() == u8"4");

    auto &points = element->Points;
    REQUIRE(points->BaseVal()->Parse(u8"1 2 3 4"));
    CHECK(points->AnimVal()->NumberOfItems() == 2);

    auto &transforms = element->Transform;
    transforms->BaseVal()->Parse(u8"translate(1 2)");
    REQUIRE_FALSE(transforms->BaseVal()->Items()[0]->Matrix().SetA(2).HasException());
    CHECK(transforms->IsDirty());
    CHECK(transforms->AnimVal()->ValueAsString() == u8"matrix(2 0 0 1 1 2)");
  }

  TEST_CASE("AnimatedProperty: enumerations", "[SVG][AnimatedProperty]")
  {
    auto document = ResolverFixture::Parse(u8"<svg></svg>");
    auto element = CreateTestSVGElement(*document);

    auto &units = element->Units;
    CHECK(units->BaseVal() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    CHECK(units->AnimVal() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    CHECK(units->CurrentValue<SVGUnitTypes::SVGUnitType>() == SVGUnitTypes::SVG_UNIT_TYPE_USERSPACEONUSE);
    CHECK(units->BaseValAsString() == u8"userSpaceOnUse");

    // The DOM can't set 0 or a value beyond the enumeration.
    CHECK(units->SetBaseVal(0).GetException().Code() == ExceptionCode::TypeError);
    CHECK(units->SetBaseVal(3).GetException().Code() == ExceptionCode::TypeError);
    CHECK_FALSE(units->IsDirty());

    REQUIRE_FALSE(units->SetBaseVal(SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX).HasException());
    CHECK(units->IsDirty());
    CHECK(units->Synchronize() == DOMString(u8"objectBoundingBox"));
    CHECK_FALSE(units->Synchronize());

    // Orientations are enumerations too, set to auto-start-reverse by parsing.
    auto &orient = element->OrientType;
    CHECK(orient->BaseVal() == ToUnderlying(svg::MarkerOrient::Angle));
    orient->SetBaseValInternal(svg::MarkerOrient::AutoStartReverse);
    CHECK(orient->BaseVal() == ToUnderlying(svg::MarkerOrient::AutoStartReverse));
    CHECK(orient->BaseValAsString() == u8"auto-start-reverse");
  }
}
