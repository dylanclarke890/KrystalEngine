#include "Krystal.Web/Css/Values/Units/UnitInfo.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Values/Units/UnitType.hpp"

namespace krys::web::css::tests
{
  TEST_CASE("ParseUnitType", "[CSS][Units]")
  {
    CHECK(ParseUnitType(u8"px") == UnitType::px);
    CHECK(ParseUnitType(u8"PX") == UnitType::px);
    CHECK(ParseUnitType(u8"Em") == UnitType::em);
    CHECK(ParseUnitType(u8"q") == UnitType::Q);
    CHECK(ParseUnitType(u8"Q") == UnitType::Q);
    CHECK(ParseUnitType(u8"s") == UnitType::s);
    CHECK(ParseUnitType(u8"x") == UnitType::x);
    CHECK(ParseUnitType(u8"kHz") == UnitType::khz);
    CHECK(ParseUnitType(u8"dvmax") == UnitType::dvmax);
    CHECK(ParseUnitType(u8"cqmin") == UnitType::cqmin);
    CHECK(ParseUnitType(u8"dppx") == UnitType::dppx);
    CHECK(ParseUnitType(u8"turn") == UnitType::turn);
    CHECK(ParseUnitType(u8"__qem") == UnitType::QuirkyEm);

    CHECK(ParseUnitType(u8"") == UnitType::Unknown);
    CHECK(ParseUnitType(u8"foo") == UnitType::Unknown);
    CHECK(ParseUnitType(u8"pxx") == UnitType::Unknown);
    CHECK(ParseUnitType(u8"%") == UnitType::Unknown);
    CHECK(ParseUnitType(u8"number") == UnitType::Unknown);

    static_assert(ParseUnitType(u8"rem") == UnitType::rem);
  }

  TEST_CASE("NumericKindForUnitType", "[CSS][Units]")
  {
    CHECK(NumericKindForUnitType(UnitType::Number) == NumericKind::Number);
    CHECK(NumericKindForUnitType(UnitType::Integer) == NumericKind::Integer);
    CHECK(NumericKindForUnitType(UnitType::Percentage) == NumericKind::Percentage);
    for (auto unit : {UnitType::px, UnitType::Q, UnitType::em, UnitType::QuirkyEm, UnitType::rem,
                      UnitType::vw, UnitType::dvi, UnitType::cqw})
    {
      INFO(static_cast<int>(unit));
      CHECK(NumericKindForUnitType(unit) == NumericKind::Length);
    }
    CHECK(NumericKindForUnitType(UnitType::turn) == NumericKind::Angle);
    CHECK(NumericKindForUnitType(UnitType::ms) == NumericKind::Time);
    CHECK(NumericKindForUnitType(UnitType::khz) == NumericKind::Frequency);
    CHECK(NumericKindForUnitType(UnitType::x) == NumericKind::Resolution);
    CHECK(NumericKindForUnitType(UnitType::fr) == NumericKind::Flex);
    CHECK_FALSE(NumericKindForUnitType(UnitType::Unknown));
  }

  TEST_CASE("UnitTypeString", "[CSS][Units]")
  {
    CHECK(ToNarrow(UnitTypeString(UnitType::px)) == "px");
    CHECK(ToNarrow(UnitTypeString(UnitType::Percentage)) == "%");
    CHECK(ToNarrow(UnitTypeString(UnitType::Q)) == "q");
    CHECK(ToNarrow(UnitTypeString(UnitType::dvmax)) == "dvmax");
    CHECK(ToNarrow(UnitTypeString(UnitType::khz)) == "khz");
    CHECK(ToNarrow(UnitTypeString(UnitType::x)) == "x");

    // Units that don't serialise with a suffix.
    CHECK(ToNarrow(UnitTypeString(UnitType::QuirkyEm)) == "em");

    for (auto unit : {UnitType::Number, UnitType::Integer, UnitType::Unknown})
    {
      INFO(static_cast<int>(unit));
      CHECK(UnitTypeString(unit).empty());
    }
  }

  TEST_CASE("Units: every unit's name parses back to it", "[CSS][Units]")
  {
    for (size_t i = 0uz; i < (ToUnderlying(MaxEnumValue(UnitType {})) + 1uz); ++i)
    {
      auto unit = static_cast<UnitType>(i);
      auto name = UnitTypeString(unit);
      INFO(i);
      // Every length, angle, time, frequency, resolution and flex unit has a name, but QuirkyEm.
      auto kind = NumericKindForUnitType(unit);
      if (unit != UnitType::QuirkyEm && kind && kind != NumericKind::Number && kind != NumericKind::Integer)
      {
        CHECK_FALSE(name.empty());
      }
      if (!name.empty() && unit != UnitType::Percentage && unit != UnitType::QuirkyEm)
      {
        CHECK(ParseUnitType(name) == unit);
      }
    }
  }

  TEST_CASE("IsLength", "[CSS][Units]")
  {
    for (auto unit :
         {UnitType::px, UnitType::cm, UnitType::mm, UnitType::in, UnitType::pt, UnitType::pc, UnitType::Q,
          UnitType::em, UnitType::ex, UnitType::rem, UnitType::lh, UnitType::cap, UnitType::ch, UnitType::ic,
          UnitType::QuirkyEm, UnitType::vw, UnitType::dvi, UnitType::cqw, UnitType::cqmax})
    {
      INFO(static_cast<int>(unit));
      CHECK(IsLength(unit));
    }

    for (auto unit : {UnitType::Number, UnitType::Integer, UnitType::Percentage, UnitType::deg, UnitType::s,
                      UnitType::hz, UnitType::dppx, UnitType::fr, UnitType::Unknown})
    {
      INFO(static_cast<int>(unit));
      CHECK_FALSE(IsLength(unit));
    }
  }

  TEST_CASE("IsFontRelativeLength", "[CSS][Units]")
  {
    for (auto unit : {UnitType::em, UnitType::ex, UnitType::lh, UnitType::cap, UnitType::ch, UnitType::ic,
                      UnitType::QuirkyEm, UnitType::rem, UnitType::rex, UnitType::rlh, UnitType::rcap,
                      UnitType::rch, UnitType::ric})
    {
      INFO(static_cast<int>(unit));
      CHECK(IsFontRelativeLength(unit));
    }

    CHECK_FALSE(IsFontRelativeLength(UnitType::px));
    CHECK_FALSE(IsFontRelativeLength(UnitType::vw));
    CHECK_FALSE(IsFontRelativeLength(UnitType::Percentage));
  }

  TEST_CASE("IsRootFontRelativeLength", "[CSS][Units]")
  {
    for (auto unit :
         {UnitType::rem, UnitType::rex, UnitType::rlh, UnitType::rcap, UnitType::rch, UnitType::ric})
    {
      INFO(static_cast<int>(unit));
      CHECK(IsRootFontRelativeLength(unit));
    }

    CHECK_FALSE(IsRootFontRelativeLength(UnitType::em));
    CHECK_FALSE(IsRootFontRelativeLength(UnitType::lh));
  }

  TEST_CASE("IsFontIndependentLength", "[CSS][Units]")
  {
    for (auto unit :
         {UnitType::px, UnitType::cm, UnitType::mm, UnitType::Q, UnitType::in, UnitType::pt, UnitType::pc})
    {
      INFO(static_cast<int>(unit));
      CHECK(IsFontIndependentLength(unit));
    }

    CHECK_FALSE(IsFontIndependentLength(UnitType::em));
  }
}
