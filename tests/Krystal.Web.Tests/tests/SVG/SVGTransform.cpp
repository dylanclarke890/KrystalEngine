#include "Krystal.Web/SVG/SVGTransform.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web.Tests/SVG/PropertyTestUtils.hpp"
#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include <cmath>
#include <numbers>

namespace krys::web::svg::tests
{
  using Catch::Approx;

  TEST_CASE("SVGTransform: type, angle and matrix",
            "[SVG][SVGTransform][svg2:__svg__SVGTransform__type][svg2:__svg__SVGTransform__angle]")
  {
    auto transform = SVGTransform::Create();
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_MATRIX);
    CHECK(transform->Angle() == 0);
    CHECK(transform->ValueAsString() == u8"matrix(1 0 0 1 0 0)");

    REQUIRE_FALSE(transform->SetTranslate(10, 20).HasException());
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_TRANSLATE);
    CHECK(transform->Matrix().Value() == AffineTransform(1, 0, 0, 1, 10, 20));
    CHECK(transform->ValueAsString() == u8"translate(10 20)");

    REQUIRE_FALSE(transform->SetScale(2, 3).HasException());
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_SCALE);
    CHECK(transform->ValueAsString() == u8"scale(2 3)");

    REQUIRE_FALSE(transform->SetRotate(90, 5, 5).HasException());
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_ROTATE);
    CHECK(transform->Angle() == 90);
    CHECK(transform->ValueAsString() == u8"rotate(90 5 5)");
    REQUIRE_FALSE(transform->SetRotate(45, 0, 0).HasException());
    CHECK(transform->ValueAsString() == u8"rotate(45)");

    REQUIRE_FALSE(transform->SetSkewX(30).HasException());
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_SKEWX);
    CHECK(transform->Angle() == 30);
    CHECK(transform->Matrix().Value().C() == Approx(std::tan(std::numbers::pi / 6)));
    REQUIRE_FALSE(transform->SetSkewY(15).HasException());
    CHECK(transform->ValueAsString() == u8"skewY(15)");
  }

  TEST_CASE("SVGTransform: setMatrix", "[SVG][SVGTransform][svg2:__svg__SVGTransform__setMatrix]")
  {
    auto transform = SVGTransform::Create(svg::TransformType::Rotate);
    // The members a dictionary leaves out are the identity's.
    REQUIRE_FALSE(transform->SetMatrix({.A = 2, .E = 5}).HasException());
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_MATRIX);
    CHECK(transform->Angle() == 0);
    CHECK(transform->Matrix().Value() == AffineTransform(2, 0, 0, 1, 5, 0));
  }

  TEST_CASE("SVGTransform: its matrix object", "[SVG][SVGTransform][svg2:__svg__SVGTransform__matrix]")
  {
    RecordingPropertyOwner owner;
    auto transform = SVGTransform::Create(svg::Transform::Rotation(90, {}));
    transform->Attach(&owner, svg::PropertyAccess::ReadWrite);
    auto &matrix = transform->Matrix();

    // The matrix object is kept in step with the transform...
    REQUIRE_FALSE(transform->SetTranslate(1, 2).HasException());
    CHECK(&transform->Matrix() == &matrix);
    CHECK(matrix.Value() == AffineTransform(1, 0, 0, 1, 1, 2));

    // ...and a change to it makes the transform the matrix() it holds, reserialised for the owner.
    owner.Committed.clear();
    REQUIRE_FALSE(matrix.SetA(3).HasException());
    CHECK(transform->Type() == SVGTransform::SVG_TRANSFORM_MATRIX);
    CHECK(transform->ValueAsString() == u8"matrix(3 0 0 1 1 2)");
    REQUIRE(owner.Committed.size() == 1);
    CHECK(owner.Committed[0] == transform.get());

    // A read-only transform's matrix object is read only too.
    transform->Detach();
    transform->Attach(&owner, svg::PropertyAccess::ReadOnly);
    CHECK(transform->SetScale(1, 1) == ExceptionCode::NoModificationAllowedError);
    CHECK(matrix.SetA(1) == ExceptionCode::NoModificationAllowedError);

    // A clone has a matrix object of its own.
    auto clone = transform->Clone();
    CHECK(&clone->Matrix() != &matrix);
    CHECK(clone->Matrix().Value() == matrix.Value());
  }
}
