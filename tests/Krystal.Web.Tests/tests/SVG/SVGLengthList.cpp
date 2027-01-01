#include "Krystal.Web/SVG/SVGLengthList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/CSS/ValueTestUtils.hpp"
#include "Krystal.Web.Tests/SVG/PropertyTestUtils.hpp"

namespace krys::web::svg::tests
{
  TEST_CASE("SVGLengthList: parsing and serialising", "[SVG][SVGLengthList]")
  {
    auto list = SVGLengthList::Create(svg::LengthDirection::Horizontal);
    CHECK(list->Direction() == svg::LengthDirection::Horizontal);

    CHECK(list->Parse(u8"  10px, 20%   3em,4 "));
    REQUIRE(list->NumberOfItems() == 4);
    CHECK(list->Items()[1]->UnitType() == SVGLength::SVG_LENGTHTYPE_PERCENTAGE);
    CHECK(list->Items()[1]->Value().Direction() == svg::LengthDirection::Horizontal);
    CHECK(list->ValueAsString() == u8"10px 20% 3em 4");

    // One bad length, or none between commas, is an error in all of it.
    for (const auto *invalid : {u8"1px 2qq 3px", u8"1px,,2px", u8",1px"})
    {
      CHECK(list->Parse(u8"5px"));
      CHECK_FALSE(list->Parse(invalid));
      CHECK(list->IsEmpty());
    }

    CHECK(list->Parse(u8""));
    CHECK(list->IsEmpty());
    CHECK(list->ValueAsString().empty());

    // The values of the items, as a list.
    CHECK(list->Parse(u8"1 2"));
    List<svg::Length> values = *list;
    CHECK(values.size() == 2);
    CHECK(values[1].ToString() == u8"2");
  }

  TEST_CASE("SVGLengthList: the list interface", "[SVG][SVGLengthList]")
  {
    RecordingPropertyOwner owner;
    auto list =
      SVGLengthList::Create(&owner, svg::PropertyAccess::ReadWrite, svg::LengthDirection::Unspecified);
    REQUIRE(list->Parse(u8"1px 2px"));

    auto appended =
      list->AppendItem(SVGLength::Create(svg::Length(svg::LengthDirection::Unspecified, u8"3px")));
    REQUIRE_FALSE(appended.HasException());
    CHECK(appended.Value()->IsAttached());
    CHECK(list->Length() == 3);
    REQUIRE(owner.Committed.size() == 1);
    CHECK(owner.Committed[0] == list.get());

    // An item in a list commits its changes through the list.
    REQUIRE_FALSE(list->Items()[0]->SetValueAsString(u8"7px").HasException());
    REQUIRE(owner.Committed.size() == 2);
    CHECK(owner.Committed[1] == list.get());
    CHECK(list->ValueAsString() == u8"7px 2px 3px");

    // An item already in a list is cloned rather than moved.
    auto other = SVGLengthList::Create();
    auto item = list->GetItem(1);
    REQUIRE_FALSE(item.HasException());
    auto inserted = other->InsertItemBefore(Ref {item.Value()}, 5);
    REQUIRE_FALSE(inserted.HasException());
    CHECK(inserted.Value().get() != item.Value().get());
    CHECK(other->ValueAsString() == u8"2px");
    CHECK(list->Length() == 3);

    auto replaced =
      list->ReplaceItem(SVGLength::Create(svg::Length(svg::LengthDirection::Unspecified, u8"9px")), 0);
    REQUIRE_FALSE(replaced.HasException());
    CHECK(list->ValueAsString() == u8"9px 2px 3px");

    auto removed = list->RemoveItem(2);
    REQUIRE_FALSE(removed.HasException());
    CHECK_FALSE(removed.Value()->IsAttached());
    CHECK(list->ValueAsString() == u8"9px 2px");

    CHECK(list->GetItem(2).GetException().Code() == ExceptionCode::IndexSizeError);
    CHECK(list->RemoveItem(2).GetException().Code() == ExceptionCode::IndexSizeError);
    CHECK(list->ReplaceItem(SVGLength::Create(), 2).GetException().Code() == ExceptionCode::IndexSizeError);
    CHECK(list->IsSupportedPropertyIndex(1));
    CHECK_FALSE(list->IsSupportedPropertyIndex(2));

    auto initialised =
      list->Initialize(SVGLength::Create(svg::Length(svg::LengthDirection::Unspecified, u8"4em")));
    REQUIRE_FALSE(initialised.HasException());
    CHECK(list->ValueAsString() == u8"4em");

    REQUIRE_FALSE(list->Clear().HasException());
    CHECK(list->IsEmpty());

    // A read-only copy, as an animated list's animVal is.
    REQUIRE(list->Parse(u8"1px 2px"));
    auto readOnly = SVGLengthList::Create(*list, svg::PropertyAccess::ReadOnly);
    CHECK(readOnly->ValueAsString() == u8"1px 2px");
    CHECK(readOnly->Items()[0]->IsReadOnly());
    auto code = ExceptionCode::NoModificationAllowedError;
    CHECK(readOnly->Clear().GetException().Code() == code);
    CHECK(readOnly->AppendItem(SVGLength::Create()).GetException().Code() == code);
    CHECK(readOnly->Items()[0]->SetValueAsString(u8"3px").GetException().Code() == code);

    // Copying a list copies its values into new items.
    *readOnly = *SVGLengthList::Create();
    CHECK(readOnly->IsEmpty());
    readOnly->Resize(2);
    CHECK(readOnly->ValueAsString() == u8"0 0");
  }
}
