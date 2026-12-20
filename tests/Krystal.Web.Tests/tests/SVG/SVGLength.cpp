#include "Krystal.Web/SVG/SVGLength.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/PropertyTestUtils.hpp"
#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"

namespace krys::web::svg::tests
{
  TEST_CASE("SVGLength: unitType", "[SVG][SVGLength][svg2:__svg__SVGLength__unitType]")
  {
    auto length = SVGLength::Create();
    CHECK(length->UnitType() == SVGLength::SVG_LENGTHTYPE_NUMBER);

    auto type = [&](DOMStringView string)
    {
      REQUIRE_FALSE(length->SetValueAsString(string).HasException());
      return length->UnitType();
    };
    CHECK(type(u8"1") == SVGLength::SVG_LENGTHTYPE_NUMBER);
    CHECK(type(u8"1%") == SVGLength::SVG_LENGTHTYPE_PERCENTAGE);
    CHECK(type(u8"1em") == SVGLength::SVG_LENGTHTYPE_EMS);
    CHECK(type(u8"1ex") == SVGLength::SVG_LENGTHTYPE_EXS);
    CHECK(type(u8"1px") == SVGLength::SVG_LENGTHTYPE_PX);
    CHECK(type(u8"1cm") == SVGLength::SVG_LENGTHTYPE_CM);
    CHECK(type(u8"1mm") == SVGLength::SVG_LENGTHTYPE_MM);
    CHECK(type(u8"1in") == SVGLength::SVG_LENGTHTYPE_IN);
    CHECK(type(u8"1pt") == SVGLength::SVG_LENGTHTYPE_PT);
    CHECK(type(u8"1pc") == SVGLength::SVG_LENGTHTYPE_PC);
    // "For example, for a <length> with a ch unit or one that has a non-scalar value such as calc(),
    // SVG_LENGTHTYPE_UNKNOWN would be returned."
    CHECK(type(u8"3ch") == SVGLength::SVG_LENGTHTYPE_UNKNOWN);
    CHECK(type(u8"calc(1px + 1%)") == SVGLength::SVG_LENGTHTYPE_UNKNOWN);
  }

  TEST_CASE("SVGLength: value", "[SVG][SVGLength][svg2:__svg__SVGLength__value]")
  {
    auto length = SVGLength::Create();
    REQUIRE_FALSE(length->NewValueSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_PX, 12).HasException());
    CHECK(length->ValueForBindings() == 12);

    // Without an associated element, percentages are of 100 and em of the initial font size.
    REQUIRE_FALSE(length->SetValueAsString(u8"30%").HasException());
    CHECK(length->ValueForBindings() == 30);
    REQUIRE_FALSE(length->SetValueAsString(u8"2em").HasException());
    CHECK(length->ValueForBindings() == 32);
    // What can't be resolved without an element is 0.
    REQUIRE_FALSE(length->SetValueAsString(u8"2vw").HasException());
    CHECK(length->ValueForBindings() == 0);

    // Setting the value keeps the unit, as Chrome and Firefox do (see DIFFERENCES.md).
    REQUIRE_FALSE(length->SetValueAsString(u8"1in").HasException());
    REQUIRE_FALSE(length->SetValueForBindings(48).HasException());
    CHECK(length->ValueAsString() == u8"0.5in");
    REQUIRE_FALSE(length->SetValueAsString(u8"calc(1px + 1%)").HasException());
    REQUIRE_FALSE(length->SetValueForBindings(5).HasException());
    CHECK(length->ValueAsString() == u8"5");
    REQUIRE_FALSE(length->SetValueAsString(u8"1vw").HasException());
    CHECK(length->SetValueForBindings(5) == ExceptionCode::NotSupportedError);
  }

  TEST_CASE("SVGLength: valueInSpecifiedUnits",
            "[SVG][SVGLength][svg2:__svg__SVGLength__valueInSpecifiedUnits]")
  {
    auto length = SVGLength::Create();
    REQUIRE_FALSE(length->SetValueAsString(u8"12%").HasException());
    CHECK(length->ValueInSpecifiedUnits() == 12);
    REQUIRE_FALSE(length->SetValueInSpecifiedUnits(9).HasException());
    CHECK(length->ValueAsString() == u8"9%");

    // "0 would be returned for non-scalar values like calc(12px + 5%)", and setting it makes a number.
    REQUIRE_FALSE(length->SetValueAsString(u8"calc(12px + 5%)").HasException());
    CHECK(length->ValueInSpecifiedUnits() == 0);
    REQUIRE_FALSE(length->SetValueInSpecifiedUnits(3).HasException());
    CHECK(length->ValueAsString() == u8"3");
  }

  TEST_CASE("SVGLength: valueAsString", "[SVG][SVGLength][svg2:__svg__SVGLength__valueAsString]")
  {
    auto length = SVGLength::Create();
    CHECK(length->ValueAsString() == u8"0");
    REQUIRE_FALSE(length->SetValueAsString(u8" 2.5cm ").HasException());
    CHECK(length->ValueAsString() == u8"2.5cm");
    CHECK(length->SetValueAsString(u8"3 px") == ExceptionCode::SyntaxError);
    CHECK(length->SetValueAsString(u8"") == ExceptionCode::SyntaxError);
    CHECK(length->ValueAsString() == u8"2.5cm");
  }

  TEST_CASE("SVGLength: newValueSpecifiedUnits",
            "[SVG][SVGLength][svg2:__svg__SVGLength__newValueSpecifiedUnits]")
  {
    auto length = SVGLength::Create();
    REQUIRE_FALSE(length->NewValueSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_PERCENTAGE, 12).HasException());
    CHECK(length->ValueAsString() == u8"12%");
    REQUIRE_FALSE(length->NewValueSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_NUMBER, 4).HasException());
    CHECK(length->ValueAsString() == u8"4");
    CHECK(length->NewValueSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_UNKNOWN, 1)
          == ExceptionCode::NotSupportedError);
    CHECK(length->NewValueSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_PC + 1, 1)
          == ExceptionCode::NotSupportedError);
    CHECK(length->ValueAsString() == u8"4");
  }

  TEST_CASE("SVGLength: convertToSpecifiedUnits",
            "[SVG][SVGLength][svg2:__svg__SVGLength__convertToSpecifiedUnits]")
  {
    auto length = SVGLength::Create();
    REQUIRE_FALSE(length->SetValueAsString(u8"24px").HasException());
    REQUIRE_FALSE(length->ConvertToSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_PT).HasException());
    CHECK(length->ValueAsString() == u8"18pt");
    // Without an associated element, percentages are of 100 and em of the initial font size.
    REQUIRE_FALSE(length->ConvertToSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_PERCENTAGE).HasException());
    CHECK(length->ValueAsString() == u8"24%");
    REQUIRE_FALSE(length->ConvertToSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_EMS).HasException());
    CHECK(length->ValueAsString() == u8"1.5em");
    REQUIRE_FALSE(length->ConvertToSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_NUMBER).HasException());
    CHECK(length->ValueAsString() == u8"24");
    CHECK(length->ConvertToSpecifiedUnits(0) == ExceptionCode::NotSupportedError);
    // An ex can't be resolved without an element.
    CHECK(length->ConvertToSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_EXS) == ExceptionCode::NotSupportedError);
  }

  TEST_CASE("SVGLength: owners and read-only lengths", "[SVG][SVGLength][svg2:InterfaceSVGLength]")
  {
    RecordingPropertyOwner owner;
    auto length = SVGLength::Create(&owner, svg::PropertyAccess::ReadWrite,
                                    svg::Length(svg::LengthDirection::Horizontal));
    CHECK(length->IsAttached());

    REQUIRE_FALSE(length->SetValueAsString(u8"5px").HasException());
    REQUIRE_FALSE(length->NewValueSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_MM, 2).HasException());
    REQUIRE(owner.Committed.size() == 2);
    CHECK(owner.Committed[0] == length.get());

    // A failed change isn't committed.
    CHECK(length->SetValueAsString(u8"oops").HasException());
    CHECK(owner.Committed.size() == 2);

    // The owner marks the property dirty; synchronising gives the attribute's new value once.
    length->SetDirty();
    CHECK(length->Synchronize() == DOMString(u8"2mm"));
    CHECK_FALSE(length->Synchronize());

    auto clone = length->Clone();
    CHECK(clone.get() != length.get());
    CHECK_FALSE(clone->IsAttached());
    CHECK(clone->ValueAsString() == u8"2mm");

    auto readOnly = SVGLength::Create(&owner, svg::PropertyAccess::ReadOnly);
    auto code = ExceptionCode::NoModificationAllowedError;
    CHECK(readOnly->SetValueAsString(u8"1px") == code);
    CHECK(readOnly->SetValueForBindings(1) == code);
    CHECK(readOnly->SetValueInSpecifiedUnits(1) == code);
    CHECK(readOnly->NewValueSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_PX, 1) == code);
    CHECK(readOnly->ConvertToSpecifiedUnits(SVGLength::SVG_LENGTHTYPE_PX) == code);
    CHECK(owner.Committed.size() == 2);

    length->Detach();
    CHECK_FALSE(length->IsAttached());
    CHECK(length->Access() == svg::PropertyAccess::ReadWrite);
  }
}
