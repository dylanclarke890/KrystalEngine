#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"
#include "catch2/catch_approx.hpp"
#include "catch2/catch_test_macros.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

namespace krys::web::tests
{
  namespace
  {
    using Type = TransformOperationType;

    KRYS_NODISCARD TransformationMatrix AppliedOperation(const TransformOperation &operation) noexcept
    {
      TransformationMatrix matrix;
      operation.Apply(matrix);
      return matrix;
    }
  }

  TEST_CASE("TransformOperation", "[Graphics][Transforms][TransformOperations]")
  {
    SECTION("apply")
    {
      auto translate = AppliedOperation({TranslateOperation {10, 20}, Type::Translate});
      CHECK(translate.E() == 10);
      CHECK(translate.F() == 20);

      auto scale = AppliedOperation({ScaleOperation {2, 3}, Type::Scale});
      CHECK(scale.A() == 2);
      CHECK(scale.D() == 3);

      auto rotate = AppliedOperation({RotateOperation {0, 0, 1, 90}, Type::Rotate});
      CHECK(rotate.B() == Catch::Approx(1));
      CHECK(rotate.C() == Catch::Approx(-1));

      auto skew = AppliedOperation({SkewOperation {45, 0}, Type::SkewX});
      CHECK(skew.C() == Catch::Approx(1));

      auto perspective = AppliedOperation(TransformOperation(PerspectiveOperation {100.f}));
      CHECK(perspective.M34() == Catch::Approx(-0.01));
      CHECK(AppliedOperation(TransformOperation(PerspectiveOperation {})).IsIdentity());
      // Distances under 1px are drawn as 1px.
      CHECK(PerspectiveOperation {0.25f}.UsedDistance() == 1.0f);

      auto matrix = AppliedOperation(TransformOperation(MatrixOperation {1, 0, 0, 1, 5, 6}));
      CHECK(matrix.F() == 6);

      TransformationMatrix matrix3D;
      matrix3D.Translate3d(1, 2, 3);
      CHECK(AppliedOperation(TransformOperation(Matrix3DOperation(matrix3D))) == matrix3D);
    }

    SECTION("equality")
    {
      CHECK(TransformOperation({TranslateOperation {1, 2}, Type::Translate})
            == TransformOperation({TranslateOperation {1, 2}, Type::Translate}));
      CHECK_FALSE(TransformOperation({TranslateOperation {1, 2}, Type::Translate})
                  == TransformOperation({TranslateOperation {1, 2}, Type::TranslateX}));
      CHECK_FALSE(TransformOperation({ScaleOperation {1, 2}, Type::Scale})
                  == TransformOperation({TranslateOperation {1, 2}, Type::Translate}));

      // Matrices are copied with their operations.
      const TransformOperation matrix3D(Matrix3DOperation(TransformationMatrix().Scale(2)));
      const auto copy = matrix3D;
      CHECK(copy == matrix3D);
      CHECK(&copy.GetIf<Matrix3DOperation>()->Matrix() != &matrix3D.GetIf<Matrix3DOperation>()->Matrix());
    }

    SECTION("shared primitives")
    {
      CHECK(SharedPrimitiveType(Type::Translate, Type::Translate3D) == Type::Translate3D);
      CHECK(SharedPrimitiveType(Type::Translate, Type::Translate) == Type::Translate);
      CHECK_FALSE(SharedPrimitiveType(Type::Translate, Type::Rotate));
      CHECK_FALSE(SharedPrimitiveType(Type::SkewX, Type::Skew));
      CHECK(TransformOperation({TranslateOperation {0, 2}, Type::TranslateY}).PrimitiveType()
            == Type::Translate);
      CHECK(TransformOperation({TranslateOperation {0, 0, 3}, Type::TranslateZ}).PrimitiveType()
            == Type::Translate3D);
      // A translation's primitive depends on whether it moves along z, not on its type.
      CHECK(TransformOperation({TranslateOperation {}, Type::TranslateZ}).PrimitiveType() == Type::Translate);
      CHECK(TransformOperation({RotateOperation {1, 0, 0, 5}, Type::RotateX}).PrimitiveType()
            == Type::Rotate3D);
    }

    SECTION("blend")
    {
      const TransformOperation from({TranslateOperation {0, 0}, Type::Translate});
      const TransformOperation to({TranslateOperation {10, 20}, Type::Translate});
      const auto blended = Blend(&from, to, BlendingContext {0.5});
      CHECK(*blended.GetIf<TranslateOperation>() == TranslateOperation {5, 10});

      CHECK(BlendToIdentity(to, BlendingContext {0.25}).GetIf<TranslateOperation>()->X == 7.5f);

      const auto scale = Blend(nullptr, {ScaleOperation {3, 3}, Type::Scale}, BlendingContext {0.5});
      CHECK(scale.GetIf<ScaleOperation>()->X == 2);

      const auto rotated =
        Blend(nullptr, {RotateOperation {0, 0, 1, 90}, Type::Rotate}, BlendingContext {0.5});
      CHECK(rotated.GetIf<RotateOperation>()->Angle == 45);

      // 2D and 3D forms blend as the 3D one.
      const TransformOperation translateZ({TranslateOperation {0, 0, 4}, Type::TranslateZ});
      CHECK(Blend(&from, translateZ, BlendingContext {0.5}).GetType() == Type::Translate3D);

      // Operations without a shared primitive don't blend.
      const TransformOperation skew({SkewOperation {10, 0}, Type::SkewX});
      CHECK(Blend(&from, skew, BlendingContext {0.5}) == skew);

      // Perspectives blend through their inverses.
      const auto perspective =
        Blend(nullptr, TransformOperation(PerspectiveOperation {100.f}), BlendingContext {0.5});
      REQUIRE(perspective.GetIf<PerspectiveOperation>()->Distance);
      CHECK(*perspective.GetIf<PerspectiveOperation>()->Distance == Catch::Approx(200));
    }
  }

  TEST_CASE("TransformOperations", "[Graphics][Transforms][TransformOperations]")
  {
    const TransformOperations operations {List<TransformOperation> {
      {TranslateOperation {10, 0}, Type::Translate}, {ScaleOperation {2, 2}, Type::Scale}}};
    CHECK(operations.size() == 2);
    CHECK(operations.HasTransformOfType(Type::Scale));
    CHECK_FALSE(operations.HasTransformOfType(Type::Rotate));
    CHECK(operations.IsInvertible());
    CHECK_FALSE(operations.ContainsNonInvertibleMatrix());
    CHECK(operations == TransformOperations(operations));

    TransformationMatrix matrix;
    operations.Apply(matrix);
    CHECK(matrix.E() == 10);
    CHECK(matrix.A() == 2);

    SECTION("blend")
    {
      const TransformOperations to {List<TransformOperation> {{TranslateOperation {30, 0}, Type::Translate},
                                                              {ScaleOperation {4, 4}, Type::Scale}}};
      const auto blended = Blend(operations, to, BlendingContext {0.5});
      REQUIRE(blended.size() == 2);
      CHECK(blended[0].GetIf<TranslateOperation>()->X == 20);
      CHECK(blended[1].GetIf<ScaleOperation>()->X == 3);

      // A shorter list blends its missing operations from identity.
      const auto fromShorter =
        Blend(TransformOperations {{TranslateOperation {10, 0}, Type::Translate}}, to, BlendingContext {0.5});
      REQUIRE(fromShorter.size() == 2);
      CHECK(fromShorter[1].GetIf<ScaleOperation>()->X == 2.5);

      // Mismatched primitives fall back to a matrix blend.
      const auto mismatched =
        Blend(TransformOperations {{RotateOperation {0, 0, 1, 90}, Type::Rotate}},
              TransformOperations {{TranslateOperation {10, 0}, Type::Translate}}, BlendingContext {0.5});
      REQUIRE(mismatched.size() == 1);
      CHECK(mismatched[0].GetType() == Type::Matrix3D);
    }

    SECTION("non-invertible")
    {
      const TransformOperations singular {{ScaleOperation {0, 1}, Type::Scale}};
      CHECK_FALSE(singular.IsInvertible());
      const TransformOperations matrixSingular {TransformOperation(MatrixOperation {0, 0, 0, 0, 0, 0})};
      CHECK(matrixSingular.ContainsNonInvertibleMatrix());
    }
  }
}
