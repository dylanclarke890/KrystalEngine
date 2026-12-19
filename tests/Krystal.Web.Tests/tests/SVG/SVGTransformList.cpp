#include "Krystal.Web/SVG/SVGTransformList.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/SVG/PropertyTestUtils.hpp"
#include "Krystal.Web/SVG/Transform.hpp"

namespace krys::web::svg::tests
{
  TEST_CASE("SVGTransformList: parsing and serialising", "[SVG][SVGTransformList]")
  {
    auto list = SVGTransformList::Create();
    list->Parse(u8" translate(10) scale(2, 3),rotate(45 1 2) skewX(30) skewY(-15) matrix(1 2 3 4 5 6) ");
    REQUIRE(list->NumberOfItems() == 6);
    CHECK(list->Items()[0]->Type() == SVGTransform::SVG_TRANSFORM_TRANSLATE);
    CHECK(list->Items()[2]->Angle() == 45);
    CHECK(list->Items()[2]->Value().RotationCenter() == PointF(1, 2));
    CHECK(list->ValueAsString()
          == u8"translate(10 0) scale(2 3) rotate(45 1 2) skewX(30) skewY(-15) matrix(1 2 3 4 5 6)");

    list->Parse(u8"scale(2) rotate(90)");
    CHECK(list->ValueAsString() == u8"scale(2 2) rotate(90)");

    // Whitespace may come between a function's name and its parameters, and a comma or whitespace or both
    // between parameters and between functions; functions needn't be separated.
    list->Parse(u8"translate (1 , 2)scale(3)");
    CHECK(list->ValueAsString() == u8"translate(1 2) scale(3 3)");

    // A bad list leaves no transforms.
    for (auto bad : {u8"translate(10,)", u8"scale(1) ,", u8"rotate(1 2)", u8"skewX()", u8"translate 10",
                     u8"scale(1 2 3)", u8"spin(1)", u8"matrix(1 2 3 4 5)", u8"scale(1,,2)", u8"scale(,1)",
                     u8"scale(1) ,, scale(2)", u8"scale(1"})
    {
      list->Parse(u8"scale(2)");
      list->Parse(bad);
      INFO(std::string(bad, bad + std::char_traits<char8>::length(bad)));
      CHECK(list->IsEmpty());
    }

    // The transform types, read from the front of a string.
    DOMStringView skewY = u8"skewY(1)";
    CHECK(svg::ParseTransformType(skewY) == svg::TransformType::SkewY);
    CHECK(skewY == u8"(1)");
    DOMStringView translate = u8"translate";
    CHECK(svg::ParseTransformType(translate) == svg::TransformType::Translate);
    DOMStringView skew = u8"skew(1)";
    CHECK_FALSE(svg::ParseTransformType(skew));
    DOMStringView empty = u8"";
    CHECK_FALSE(svg::ParseTransformType(empty));
  }

  TEST_CASE("SVGTransformList: reparsing keeps the transforms of the same type", "[SVG][SVGTransformList]")
  {
    auto list = SVGTransformList::Create();
    list->Parse(u8"translate(1 2) scale(3)");
    Ref first = list->Items()[0];
    Ref second = list->Items()[1];

    list->Parse(u8"translate(4 5) rotate(6) skewX(7)");
    REQUIRE(list->NumberOfItems() == 3);
    CHECK(list->Items()[0].get() == first.get());
    CHECK(list->Items()[1].get() != second.get());
    CHECK_FALSE(second->IsAttached());
    CHECK(first->Value().ToString() == u8"translate(4 5)");

    // A shorter list drops the rest.
    list->Parse(u8"translate(8 9)");
    REQUIRE(list->NumberOfItems() == 1);
    CHECK(list->Items()[0].get() == first.get());
    CHECK(list->ValueAsString() == u8"translate(8 9)");
  }

  TEST_CASE("SVGTransformList: consolidating and concatenating",
            "[SVG][SVGTransformList][svg:__svg__SVGTransformList__consolidate]")
  {
    RecordingPropertyOwner owner;
    auto list = SVGTransformList::Create(&owner, svg::PropertyAccess::ReadWrite);

    auto empty = list->Consolidate();
    REQUIRE_FALSE(empty.HasException());
    CHECK_FALSE(empty.Value());

    list->Parse(u8"translate(10 0) scale(2)");
    CHECK(list->Concatenate() == AffineTransform(2, 0, 0, 2, 10, 0));

    auto consolidated = list->Consolidate();
    REQUIRE_FALSE(consolidated.HasException());
    REQUIRE(consolidated.Value());
    CHECK(list->NumberOfItems() == 1);
    CHECK(list->ValueAsString() == u8"matrix(2 0 0 2 10 0)");
    CHECK(owner.Committed.size() == 1);

    // Even a single transform is replaced by a new matrix().
    list->Parse(u8"translate(1 2)");
    Ref translate = list->Items()[0];
    auto single = list->Consolidate();
    REQUIRE_FALSE(single.HasException());
    CHECK(single.Value().get() == list->Items()[0].get());
    CHECK(single.Value().get() != translate.get());
    CHECK_FALSE(translate->IsAttached());
    CHECK(list->ValueAsString() == u8"matrix(1 0 0 1 1 2)");

    auto fromMatrix = list->CreateSVGTransformFromMatrix(DOMMatrix2DInit {.A = 2, .D = 3, .F = 4});
    REQUIRE_FALSE(fromMatrix.HasException());
    CHECK(fromMatrix.Value()->Value().ToString() == u8"matrix(2 0 0 3 0 4)");
    CHECK_FALSE(fromMatrix.Value()->IsAttached());

    auto readOnly = SVGTransformList::Create(*list, svg::PropertyAccess::ReadOnly);
    CHECK(readOnly->Consolidate().GetException().Code() == ExceptionCode::NoModificationAllowedError);
  }

  TEST_CASE("SVGTransform: setters, matrices and owners", "[SVG][SVGTransform]")
  {
    auto transform = SVGTransform::Create();
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_MATRIX);
    CHECK(transform->Value().ToString() == u8"matrix(1 0 0 1 0 0)");

    REQUIRE_FALSE(transform->SetRotate(90, 5, 5).HasException());
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_ROTATE);
    CHECK(transform->Angle() == 90);
    CHECK(transform->Value().ToString() == u8"rotate(90 5 5)");

    // Changing the matrix directly makes the transform a matrix.
    REQUIRE_FALSE(transform->Matrix().SetE(1).HasException());
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_MATRIX);
    CHECK(transform->Angle() == 0);

    REQUIRE_FALSE(transform->SetTranslate(1, 2).HasException());
    CHECK(transform->Value().Translate() == PointF(1, 2));
    REQUIRE_FALSE(transform->SetScale(3, 4).HasException());
    CHECK(transform->Value().Scale() == SizeF(3, 4));
    REQUIRE_FALSE(transform->SetSkewY(10).HasException());
    CHECK(transform->Value().ToString() == u8"skewY(10)");
    REQUIRE_FALSE(transform->SetMatrix(DOMMatrix2DInit {.B = 1, .E = 2}).HasException());
    CHECK(transform->Value().ToString() == u8"matrix(1 1 0 1 2 0)");

    // A change to a transform's matrix is committed through the transform and its list.
    RecordingPropertyOwner owner;
    auto list = SVGTransformList::Create(&owner, svg::PropertyAccess::ReadWrite);
    auto appended = list->AppendItem(SVGTransform::Create(svg::TransformType::SkewX));
    REQUIRE_FALSE(appended.HasException());
    REQUIRE(owner.Committed.size() == 1);
    REQUIRE_FALSE(list->Items()[0]->Matrix().SetA(2).HasException());
    REQUIRE(owner.Committed.size() == 2);
    CHECK(owner.Committed[1] == list.get());
    CHECK(list->Items()[0]->Type() == SVGTransform::SVG_TRANSFORM_MATRIX);

    // The matrices of a read-only list's transforms are read-only.
    auto readOnly = SVGTransformList::Create(*list, svg::PropertyAccess::ReadOnly);
    auto code = ExceptionCode::NoModificationAllowedError;
    CHECK(readOnly->Items()[0]->Matrix().SetA(1).GetException().Code() == code);
    CHECK(readOnly->Items()[0]->SetSkewX(1).GetException().Code() == code);

    // Removed from the list, the transform and its matrix are writable again.
    auto removed = list->RemoveItem(0);
    REQUIRE_FALSE(removed.HasException());
    CHECK_FALSE(removed.Value()->Matrix().IsReadOnly());

    auto clone = transform->Clone();
    CHECK(clone->Value().ToString() == transform->Value().ToString());
    CHECK(&clone->Matrix() != &transform->Matrix());
  }

  TEST_CASE("SVGMatrix: operations", "[SVG][SVGMatrix]")
  {
    auto matrix = SVGMatrix::Create(AffineTransform(1, 0, 0, 1, 10, 20));
    CHECK(matrix->Translate(5, 5)->Value() == AffineTransform(1, 0, 0, 1, 15, 25));
    CHECK(matrix->Scale(2)->Value() == AffineTransform(2, 0, 0, 2, 10, 20));
    CHECK(matrix->ScaleNonUniform(2, 3)->Value() == AffineTransform(2, 0, 0, 3, 10, 20));
    CHECK(matrix->FlipX()->Value() == AffineTransform(-1, 0, 0, 1, 10, 20));
    CHECK(matrix->FlipY()->Value() == AffineTransform(1, 0, 0, -1, 10, 20));
    CHECK(matrix->Multiply(*SVGMatrix::Create(AffineTransform(2, 0, 0, 2, 0, 0)))->Value()
          == AffineTransform(2, 0, 0, 2, 10, 20));
    CHECK(matrix->Value() == AffineTransform(1, 0, 0, 1, 10, 20));

    auto inverse = matrix->Inverse();
    REQUIRE_FALSE(inverse.HasException());
    CHECK(inverse.Value()->Value() == AffineTransform(1, 0, 0, 1, -10, -20));
    CHECK(SVGMatrix::Create(AffineTransform(0, 0, 0, 0, 0, 0))->Inverse().GetException().Code()
          == ExceptionCode::InvalidStateError);

    CHECK(matrix->RotateFromVector(0, 1).GetException().Code() == ExceptionCode::TypeError);
    CHECK(matrix->RotateFromVector(1, 0).GetException().Code() == ExceptionCode::TypeError);
    REQUIRE_FALSE(matrix->RotateFromVector(1, 1).HasException());

    REQUIRE_FALSE(matrix->SetD(4).HasException());
    CHECK(matrix->D() == 4);
    auto readOnly = SVGMatrix::Create(nullptr, svg::PropertyAccess::ReadOnly);
    CHECK(readOnly->SetA(2).GetException().Code() == ExceptionCode::NoModificationAllowedError);
  }
}
