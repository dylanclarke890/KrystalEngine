#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Web.Tests/SVG/PropertyTestUtils.hpp"
#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/SVG/SVGPreserveAspectRatio.hpp"

namespace krys::web::svg::tests
{
  TEST_CASE("svg::PreserveAspectRatio: parsing and serialising",
            "[SVG][svg::PreserveAspectRatio][svg2:PreserveAspectRatioAttribute]")
  {
    auto string = [](DOMStringView value)
    {
      return PreserveAspectRatio::FromAttribute(value).ToString();
    };
    CHECK(PreserveAspectRatio().ToString() == u8"xMidYMid meet");
    CHECK(string(u8"none") == u8"none meet");
    CHECK(string(u8"xMinYMax slice") == u8"xMinYMax slice");
    CHECK(string(u8"  xMaxYMid  meet ") == u8"xMaxYMid meet");
    // The meet-or-slice value is kept with none, though the transform ignores it.
    CHECK(string(u8"none slice") == u8"none slice");

    // Anything else is the initial value. The keywords' case is as given, as Chrome takes them.
    for (auto bad :
         {u8"xMidYMid foo", u8"XMidYMid", u8"xMidYMi", u8"xMidYMid meat", u8"", u8"xMidYMidmeet", u8"meet"})
    {
      CHECK_FALSE(PreserveAspectRatio::Parse(bad));
    }

    // A prefix leaves what follows in the buffer.
    DOMStringView buffer = u8"xMinYMid slice, 1 2";
    auto prefix = PreserveAspectRatio::ParsePrefix(buffer);
    REQUIRE(prefix);
    CHECK(prefix->ToString() == u8"xMinYMid slice");
    CHECK(buffer == u8", 1 2");
    buffer = u8"xMaxYMax)";
    CHECK(PreserveAspectRatio::ParsePrefix(buffer)
          == PreserveAspectRatio {Alignment::XMaxYMax, MeetOrSlice::Meet});
    CHECK(buffer == u8")");
  }

  TEST_CASE("svg::PreserveAspectRatio: the transform of a viewBox",
            "[SVG][svg::PreserveAspectRatio][svg2:ComputingAViewportsTransform]")
  {
    auto transform = [](DOMStringView value, RectF viewBox)
    {
      return PreserveAspectRatio::FromAttribute(value).ViewBoxTransform(viewBox, {200, 200});
    };
    // A 100x50 viewBox in 200x200: meet scales by 2 and centres vertically.
    CHECK(transform(u8"xMidYMid", {0, 0, 100, 50}) == AffineTransform(2, 0, 0, 2, 0, 50));
    CHECK(transform(u8"xMidYMin", {0, 0, 100, 50}) == AffineTransform(2, 0, 0, 2, 0, 0));
    CHECK(transform(u8"xMinYMax", {0, 0, 100, 50}) == AffineTransform(2, 0, 0, 2, 0, 100));
    // Slice scales by 4 and centres horizontally.
    CHECK(transform(u8"xMidYMid slice", {0, 0, 100, 50}) == AffineTransform(4, 0, 0, 4, -100, 0));
    CHECK(transform(u8"xMaxYMid slice", {0, 0, 100, 50}) == AffineTransform(4, 0, 0, 4, -200, 0));
    // None stretches, from the viewBox's origin.
    CHECK(transform(u8"none slice", {10, 0, 100, 50}) == AffineTransform(2, 0, 0, 4, -20, 0));
    // The viewBox's origin is scaled with it.
    CHECK(transform(u8"xMinYMin", {10, 20, 100, 100}) == AffineTransform(2, 0, 0, 2, -20, -40));
    // An empty viewBox or viewport has no transform.
    CHECK(transform(u8"xMidYMid", {0, 0, 0, 50}).IsIdentity());
  }

  TEST_CASE("svg::PreserveAspectRatio: fitting images", "[SVG][svg::PreserveAspectRatio]")
  {
    // Meet shrinks the destination around a square image; slice crops the source.
    RectF destination(0, 0, 200, 100);
    RectF source(0, 0, 50, 50);
    PreserveAspectRatio().FitImage(destination, source);
    CHECK(destination == RectF(50, 0, 100, 100));
    CHECK(source == RectF(0, 0, 50, 50));

    destination = RectF(0, 0, 200, 100);
    PreserveAspectRatio::FromAttribute(u8"xMidYMax slice").FitImage(destination, source);
    CHECK(destination == RectF(0, 0, 200, 100));
    CHECK(source == RectF(0, 25, 50, 25));

    // None stretches, so neither changes.
    destination = RectF(0, 0, 200, 100);
    PreserveAspectRatio::FromAttribute(u8"none").FitImage(destination, source);
    CHECK(destination == RectF(0, 0, 200, 100));
    CHECK(source == RectF(0, 25, 50, 25));
  }

  TEST_CASE("SVGPreserveAspectRatio: align and meetOrSlice",
            "[SVG][SVGPreserveAspectRatio][svg2:__svg__SVGPreserveAspectRatio__align][svg2:__svg__"
            "SVGPreserveAspectRatio__meetOrSlice]")
  {
    RecordingPropertyOwner owner;
    auto value = SVGPreserveAspectRatio::Create(&owner, svg::PropertyAccess::ReadWrite);
    CHECK(value->Align() == SVGPreserveAspectRatio::SVG_PRESERVEASPECTRATIO_XMIDYMID);
    CHECK(value->MeetOrSlice() == SVGPreserveAspectRatio::SVG_MEETORSLICE_MEET);

    REQUIRE_FALSE(value->SetAlign(SVGPreserveAspectRatio::SVG_PRESERVEASPECTRATIO_NONE).HasException());
    REQUIRE_FALSE(value->SetMeetOrSlice(SVGPreserveAspectRatio::SVG_MEETORSLICE_SLICE).HasException());
    CHECK(value->ValueAsString() == u8"none slice");
    CHECK(value->MeetOrSlice() == SVGPreserveAspectRatio::SVG_MEETORSLICE_SLICE);
    CHECK(owner.Committed.size() == 2);

    // Unknown or missing constants are a TypeError, and change nothing.
    CHECK(value->SetAlign(SVGPreserveAspectRatio::SVG_PRESERVEASPECTRATIO_UNKNOWN)
          == ExceptionCode::TypeError);
    CHECK(value->SetAlign(11) == ExceptionCode::TypeError);
    CHECK(value->SetMeetOrSlice(SVGPreserveAspectRatio::SVG_MEETORSLICE_UNKNOWN) == ExceptionCode::TypeError);
    CHECK(value->SetMeetOrSlice(3) == ExceptionCode::TypeError);
    CHECK(value->ValueAsString() == u8"none slice");

    auto readOnly = SVGPreserveAspectRatio::Create(&owner, svg::PropertyAccess::ReadOnly);
    CHECK(readOnly->SetAlign(SVGPreserveAspectRatio::SVG_PRESERVEASPECTRATIO_NONE)
          == ExceptionCode::NoModificationAllowedError);
    CHECK(readOnly->SetMeetOrSlice(SVGPreserveAspectRatio::SVG_MEETORSLICE_MEET)
          == ExceptionCode::NoModificationAllowedError);
    CHECK(owner.Committed.size() == 2);
  }
}
