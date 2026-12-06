#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/Css/ValueTestUtils.hpp"
#include "Krystal.Web/Css/Modules/SVG/Specified/SVGPathData.hpp"

namespace krys::web::css::tests
{
  namespace
  {
    using TypedSVGPathData = TypedValue<css::specified::SVGPathData>;

    KRYS_NODISCARD Ref<TypedSVGPathData> TypedSVGPathDataOf(css::specified::PathFunction path) noexcept
    {
      return TypedSVGPathData::Create(css::specified::SVGPathData {krys::move(path)});
    }

    css::specified::PathFunction TypedPathFunction(CSSOMStringView d,
                                                   Maybe<css::specified::FillRule> fillRule = {})
    {
      return css::specified::PathFunction {
        css::specified::Path {.FillRule = krys::move(fillRule), .Data = {SVGPathByteStream(d)}}};
    }
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<SVGPathData>::Create", "[CSS][Values][TypedValue]")
  {
    auto value = TypedSVGPathDataOf(TypedPathFunction(u8"M 0 0 L 10 10"));
    CHECK(Is<TypedSVGPathData>(*value));
    CHECK(value->Get() == css::specified::SVGPathData {TypedPathFunction(u8"M 0 0 L 10 10")});
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<SVGPathData> serialisation", "[CSS][Values][TypedValue]")
  {
    CHECK(CssText(*TypedSVGPathDataOf(TypedPathFunction(u8"M 0 0 L 10 10"))) == "path(\"M 0 0 L 10 10\")");
    CHECK(CssText(*TypedSVGPathDataOf(TypedPathFunction(u8"M0,0l10-10z"))) == "path(\"M 0 0 l 10 -10 Z\")");
    CHECK(CssText(*TypedSVGPathDataOf(
            TypedPathFunction(u8"M 0 0", css::specified::FillRule {keywords::Evenodd {}})))
          == "path(evenodd, \"M 0 0\")");
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<SVGPathData> equality and hashing", "[CSS][Values][TypedValue]")
  {
    auto a = TypedSVGPathDataOf(TypedPathFunction(u8"M 0 0 L 10 10"));
    auto b = TypedSVGPathDataOf(TypedPathFunction(u8"M0,0L10,10"));
    auto c = TypedSVGPathDataOf(TypedPathFunction(u8"M 0 0 L 10 11"));
    auto evenodd = TypedSVGPathDataOf(
      TypedPathFunction(u8"M 0 0 L 10 10", css::specified::FillRule {keywords::Evenodd {}}));

    CHECK(*a == *b);
    CHECK_FALSE(*a == *c);
    CHECK_FALSE(*a == *evenodd);

    // Equal values hash alike.
    size_t seed = 0uz;
    size_t otherSeed = 0uz;
    CHECK(a->AddHash(seed));
    CHECK(b->AddHash(otherSeed));
    CHECK(seed == otherSeed);
  }

  TEST_CASE_METHOD(ValueFixture, "TypedValue<SVGPathData> visitation", "[CSS][Values][TypedValue]")
  {
    auto value = TypedSVGPathDataOf(TypedPathFunction(u8"M 0 0 L 1 1"));
    CHECK(Children(*value).empty());
    CHECK_FALSE(value->MayDependOnBaseUrl());
  }
}
