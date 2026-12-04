#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/Point3.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web
{
  namespace
  {
    using Type = TransformOperationType;

    KRYS_NODISCARD constexpr bool IsTranslateType(Type type) noexcept
    {
      return type == Type::TranslateX || type == Type::TranslateY || type == Type::TranslateZ
             || type == Type::Translate || type == Type::Translate3D;
    }

    KRYS_NODISCARD constexpr bool IsScaleType(Type type) noexcept
    {
      return type == Type::ScaleX || type == Type::ScaleY || type == Type::ScaleZ || type == Type::Scale
             || type == Type::Scale3D;
    }

    KRYS_NODISCARD constexpr bool IsRotateType(Type type) noexcept
    {
      return type == Type::RotateX || type == Type::RotateY || type == Type::RotateZ || type == Type::Rotate
             || type == Type::Rotate3D;
    }

    KRYS_NODISCARD constexpr bool IsSkewType(Type type) noexcept
    {
      return type == Type::SkewX || type == Type::SkewY || type == Type::Skew;
    }

    /// @brief The type @p from and @p to blend into: @p to's if they're of the same type or @p from is the
    /// identity, else their shared primitive.
    KRYS_NODISCARD Maybe<Type> BlendedType(const TransformOperation *from,
                                           const TransformOperation &to) noexcept
    {
      if (!from || from->GetType() == to.GetType())
      {
        return to.GetType();
      }
      return SharedPrimitiveType(to.PrimitiveType(), from->PrimitiveType());
    }

    /// @brief A scale factor blended: as other numbers when replacing, multiplied when added, and summed
    /// (less the identity's 1) when accumulated.
    /// @see https://drafts.csswg.org/css-transforms-2/#combining-transform-lists
    KRYS_NODISCARD double BlendScaleFactor(double from, double to, const BlendingContext &context) noexcept
    {
      switch (context.CompositeOperation)
      {
        case CompositeOperation::Replace:    return Blend(from, to, context);
        case CompositeOperation::Add:        krys_debug_assert(context.Progress == 1); return from * to;
        case CompositeOperation::Accumulate: krys_debug_assert(context.Progress == 1); return from + to - 1;
      }
      krys_unreachable();
    }

    /// @brief @p from's matrix (the identity when null) blended into @p to's, as matrices.
    KRYS_NODISCARD TransformationMatrix BlendMatrices(TransformationMatrix from, TransformationMatrix to,
                                                      const BlendingContext &context) noexcept
    {
      to.Blend(from, context.Progress, context.CompositeOperation);
      return to;
    }

    KRYS_NODISCARD MatrixOperation ToMatrixOperation(const TransformationMatrix &matrix) noexcept
    {
      return {matrix.A(), matrix.B(), matrix.C(), matrix.D(), matrix.E(), matrix.F()};
    }

    /// @brief The axis of @p rotation as a unit vector, or zero without one.
    KRYS_NODISCARD Point3F UnitAxis(const RotateOperation &rotation) noexcept
    {
      if (const double length = std::hypot(rotation.X, rotation.Y, rotation.Z))
      {
        return {static_cast<float>(rotation.X / length), static_cast<float>(rotation.Y / length),
                static_cast<float>(rotation.Z / length)};
      }
      return {};
    }

    /// @brief Rotations blend by angle about a common axis; with different axes and both angles non-zero, as
    /// matrices, the result being converted back to an axis and angle.
    /// @see https://drafts.csswg.org/css-transforms-2/#interpolation-of-transform-functions
    KRYS_NODISCARD TransformOperation BlendRotations(const RotateOperation *from, const RotateOperation &to,
                                                     Type type, const BlendingContext &context) noexcept
    {
      const double fromAngle = from ? from->Angle : 0;
      const auto fromAxis = from ? UnitAxis(*from) : Point3F(0, 0, 1);
      const auto toAxis = UnitAxis(to);
      if (!fromAngle || !to.Angle || fromAxis == toAxis)
      {
        const auto axis = !fromAngle && to.Angle ? toAxis : fromAxis;
        return {RotateOperation {axis.X(), axis.Y(), axis.Z(), Blend(fromAngle, to.Angle, context)}, type};
      }

      // Both angles are non-zero here, so there's a `from`.
      TransformationMatrix fromMatrix;
      fromMatrix.Rotate3d(from->X, from->Y, from->Z, from->Angle);
      TransformationMatrix toMatrix;
      toMatrix.Rotate3d(to.X, to.Y, to.Z, to.Angle);
      const auto blended = BlendMatrices(fromMatrix, toMatrix, context);
      TransformationMatrix::Decomposed4Type parts;
      if (!blended.Decompose4(parts))
      {
        return {context.Progress > 0.5 ? to : *from, Type::Rotate3D};
      }
      const auto &q = parts.Quaternion;
      const double length = std::hypot(q.x, q.y, q.z);
      if (length <= 0.00001)
      {
        return {RotateOperation {0, 0, 1, 0}, Type::Rotate3D};
      }
      return {RotateOperation {q.x / length, q.y / length, q.z / length, rad2deg(std::acos(q.w) * 2)},
              Type::Rotate3D};
    }

    /// @brief Perspectives blend through their inverses, as the matrices blending would; no perspective is
    /// an inverse of zero.
    KRYS_NODISCARD PerspectiveOperation BlendPerspectives(const PerspectiveOperation *from,
                                                          const PerspectiveOperation *to,
                                                          const BlendingContext &context) noexcept
    {
      const auto inverse = [](const PerspectiveOperation *perspective)
      {
        const auto distance = perspective ? perspective->UsedDistance() : null;
        return distance ? 1.0 / *distance : 0.0;
      };
      const double blended = Blend(inverse(from), inverse(to), context);
      if (blended > 0 && std::isnormal(blended))
      {
        return {static_cast<float>(1 / blended)};
      }
      return {};
    }
  }

  Maybe<TransformOperationType> SharedPrimitiveType(TransformOperationType a,
                                                    TransformOperationType b) noexcept
  {
    if (a == b)
    {
      return a;
    }
    for (const auto [twoD, threeD] :
         {std::pair {Type::Rotate, Type::Rotate3D}, std::pair {Type::Scale, Type::Scale3D},
          std::pair {Type::Translate, Type::Translate3D}})
    {
      if ((a == twoD || a == threeD) && (b == twoD || b == threeD))
      {
        return threeD;
      }
    }
    return null;
  }

#pragma region Operations

  Matrix3DOperation::Matrix3DOperation(const TransformationMatrix &matrix) noexcept
      : _matrix(CreateUnique<TransformationMatrix>(matrix))
  {
  }

  Matrix3DOperation::Matrix3DOperation(const Matrix3DOperation &other) noexcept
      : Matrix3DOperation(other.Matrix())
  {
  }

  Matrix3DOperation &Matrix3DOperation::operator=(const Matrix3DOperation &other) noexcept
  {
    *_matrix = other.Matrix();
    return *this;
  }

  Matrix3DOperation::~Matrix3DOperation() noexcept = default;

  bool Matrix3DOperation::operator==(const Matrix3DOperation &other) const noexcept
  {
    return Matrix() == other.Matrix();
  }

  Maybe<float> PerspectiveOperation::UsedDistance() const noexcept
  {
    return Distance ? Maybe<float>(std::max(1.0f, *Distance)) : null;
  }

  TransformOperation::TransformOperation(TranslateOperation operation, Type type) noexcept
      : _operation(operation), _type(type)
  {
    krys_assert(IsTranslateType(type));
  }

  TransformOperation::TransformOperation(ScaleOperation operation, Type type) noexcept
      : _operation(operation), _type(type)
  {
    krys_assert(IsScaleType(type));
  }

  TransformOperation::TransformOperation(RotateOperation operation, Type type) noexcept
      : _operation(operation), _type(type)
  {
    krys_assert(IsRotateType(type));
  }

  TransformOperation::TransformOperation(SkewOperation operation, Type type) noexcept
      : _operation(operation), _type(type)
  {
    krys_assert(IsSkewType(type));
  }

  TransformOperation::TransformOperation(MatrixOperation operation) noexcept
      : _operation(operation), _type(Type::Matrix)
  {
  }

  TransformOperation::TransformOperation(Matrix3DOperation operation) noexcept
      : _operation(krys::move(operation)), _type(Type::Matrix3D)
  {
  }

  TransformOperation::TransformOperation(PerspectiveOperation operation) noexcept
      : _operation(operation), _type(Type::Perspective)
  {
  }

  TransformOperationType TransformOperation::PrimitiveType() const noexcept
  {
    if (const auto *translate = GetIf<TranslateOperation>())
    {
      return translate->Z ? Type::Translate3D : Type::Translate;
    }
    if (IsScaleType(_type))
    {
      return _type == Type::ScaleZ || _type == Type::Scale3D ? Type::Scale3D : Type::Scale;
    }
    if (IsRotateType(_type))
    {
      return _type == Type::Rotate ? Type::Rotate : Type::Rotate3D;
    }
    return _type;
  }

  void TransformOperation::Apply(TransformationMatrix &matrix) const noexcept
  {
    krys::SwitchOn(
      _operation,
      [&](const TranslateOperation &translate) { matrix.Translate3d(translate.X, translate.Y, translate.Z); },
      [&](const ScaleOperation &scale) { matrix.Scale3d(scale.X, scale.Y, scale.Z); },
      [&](const RotateOperation &rotate)
      {
        if (_type == Type::Rotate)
        {
          matrix.Rotate(rotate.Angle);
        }
        else
        {
          matrix.Rotate3d(rotate.X, rotate.Y, rotate.Z, rotate.Angle);
        }
      },
      [&](const SkewOperation &skew) { matrix.Skew(skew.AngleX, skew.AngleY); },
      [&](const MatrixOperation &operation) { matrix.Multiply(operation.Matrix()); },
      [&](const Matrix3DOperation &operation) { matrix.Multiply(operation.Matrix()); },
      [&](const PerspectiveOperation &perspective)
      {
        if (const auto distance = perspective.UsedDistance())
        {
          matrix.ApplyPerspective(*distance);
        }
      });
  }

  TransformOperation Blend(const TransformOperation *from, const TransformOperation &to,
                           const BlendingContext &context) noexcept
  {
    const auto type = BlendedType(from, to);
    if (!type)
    {
      return to;
    }
    // Operations with a shared primitive are of the same kind.
    const auto fromAs = [&]<typename T>(const T &)
    {
      return from ? from->GetIf<T>() : nullptr;
    };
    return krys::SwitchOn(
      to.GetOperation(),
      [&](const TranslateOperation &operation) -> TransformOperation
      {
        const auto start = fromAs(operation) ? *fromAs(operation) : TranslateOperation {};
        return {TranslateOperation {Blend(start.X, operation.X, context),
                                    Blend(start.Y, operation.Y, context),
                                    Blend(start.Z, operation.Z, context)},
                *type};
      },
      [&](const ScaleOperation &operation) -> TransformOperation
      {
        const auto start = fromAs(operation) ? *fromAs(operation) : ScaleOperation {};
        return {ScaleOperation {BlendScaleFactor(start.X, operation.X, context),
                                BlendScaleFactor(start.Y, operation.Y, context),
                                BlendScaleFactor(start.Z, operation.Z, context)},
                *type};
      },
      [&](const RotateOperation &operation) -> TransformOperation
      { return BlendRotations(fromAs(operation), operation, *type, context); },
      [&](const SkewOperation &operation) -> TransformOperation
      {
        const auto start = fromAs(operation) ? *fromAs(operation) : SkewOperation {};
        return {SkewOperation {Blend(start.AngleX, operation.AngleX, context),
                               Blend(start.AngleY, operation.AngleY, context)},
                *type};
      },
      [&](const MatrixOperation &operation) -> TransformOperation
      {
        const auto start = fromAs(operation) ? fromAs(operation)->Matrix() : TransformationMatrix();
        return TransformOperation(ToMatrixOperation(BlendMatrices(start, operation.Matrix(), context)));
      },
      [&](const Matrix3DOperation &operation) -> TransformOperation
      {
        const auto start = fromAs(operation) ? fromAs(operation)->Matrix() : TransformationMatrix();
        return TransformOperation(Matrix3DOperation(BlendMatrices(start, operation.Matrix(), context)));
      },
      [&](const PerspectiveOperation &operation) -> TransformOperation
      { return TransformOperation(BlendPerspectives(fromAs(operation), &operation, context)); });
  }

  TransformOperation BlendToIdentity(const TransformOperation &from, const BlendingContext &context) noexcept
  {
    const auto type = from.GetType();
    return krys::SwitchOn(
      from.GetOperation(),
      [&](const TranslateOperation &operation) -> TransformOperation
      {
        return {TranslateOperation {Blend(operation.X, 0.0f, context), Blend(operation.Y, 0.0f, context),
                                    Blend(operation.Z, 0.0f, context)},
                type};
      },
      [&](const ScaleOperation &operation) -> TransformOperation
      {
        return {ScaleOperation {BlendScaleFactor(operation.X, 1, context),
                                BlendScaleFactor(operation.Y, 1, context),
                                BlendScaleFactor(operation.Z, 1, context)},
                type};
      },
      [&](const RotateOperation &operation) -> TransformOperation
      {
        // Accumulating onto the identity leaves the rotation as it is.
        if (context.CompositeOperation == CompositeOperation::Accumulate)
        {
          return {operation, type};
        }
        return {RotateOperation {operation.X, operation.Y, operation.Z,
                                 operation.Angle - operation.Angle * context.Progress},
                type};
      },
      [&](const SkewOperation &operation) -> TransformOperation
      {
        return {SkewOperation {Blend(operation.AngleX, 0.0, context), Blend(operation.AngleY, 0.0, context)},
                type};
      },
      [&](const MatrixOperation &operation) -> TransformOperation
      { return TransformOperation(ToMatrixOperation(BlendMatrices(operation.Matrix(), {}, context))); },
      [&](const Matrix3DOperation &operation) -> TransformOperation
      { return TransformOperation(Matrix3DOperation(BlendMatrices(operation.Matrix(), {}, context))); },
      [&](const PerspectiveOperation &operation) -> TransformOperation
      { return TransformOperation(BlendPerspectives(&operation, nullptr, context)); });
  }

#pragma endregion

#pragma region Lists

  TransformOperations::TransformOperations(TransformOperation operation) noexcept
  {
    _operations.push_back(krys::move(operation));
  }

  TransformOperations::TransformOperations(List<TransformOperation> operations) noexcept
      : _operations(krys::move(operations))
  {
  }

  void TransformOperations::Apply(TransformationMatrix &matrix, size_t start) const noexcept
  {
    for (size_t i = start; i < _operations.size(); ++i)
    {
      _operations[i].Apply(matrix);
    }
  }

  bool TransformOperations::HasTransformOfType(TransformOperationType type) const noexcept
  {
    return std::ranges::any_of(_operations,
                               [&](const auto &operation) { return operation.GetType() == type; });
  }

  bool TransformOperations::IsInvertible() const noexcept
  {
    TransformationMatrix matrix;
    Apply(matrix);
    return matrix.IsInvertible();
  }

  bool TransformOperations::ContainsNonInvertibleMatrix() const noexcept
  {
    return (HasTransformOfType(Type::Matrix) || HasTransformOfType(Type::Matrix3D)) && !IsInvertible();
  }

  TransformOperations Blend(const TransformOperations &from, const TransformOperations &to,
                            const BlendingContext &context) noexcept
  {
    // Both lists from @p start on, as one matrix each, blended: discretely when either can't be inverted.
    const bool discrete = from.ContainsNonInvertibleMatrix() || to.ContainsNonInvertibleMatrix();
    const auto blendRestAsMatrices = [&](size_t start)
    {
      TransformationMatrix fromMatrix;
      from.Apply(fromMatrix, start);
      TransformationMatrix toMatrix;
      to.Apply(toMatrix, start);
      const BlendingContext matrixContext =
        discrete ? BlendingContext {context.Progress < 0.5 ? 0.0 : 1.0} : context;
      return TransformOperation(Matrix3DOperation(BlendMatrices(fromMatrix, toMatrix, matrixContext)));
    };
    if (discrete)
    {
      return TransformOperations {blendRestAsMatrices(0)};
    }

    const size_t count = std::max(from.size(), to.size());
    const bool bothHaveOperations = !from.empty() && !to.empty();
    List<TransformOperation> operations;
    operations.reserve(count);
    for (size_t i = 0; i < count; ++i)
    {
      const auto *fromOperation = i < from.size() ? &from[i] : nullptr;
      const auto *toOperation = i < to.size() ? &to[i] : nullptr;
      if (bothHaveOperations && fromOperation && toOperation
          && !SharedPrimitiveType(toOperation->PrimitiveType(), fromOperation->PrimitiveType())
          && fromOperation->GetType() != toOperation->GetType())
      {
        operations.push_back(blendRestAsMatrices(i));
        break;
      }
      if (!toOperation)
      {
        operations.push_back(BlendToIdentity(*fromOperation, context));
      }
      else if (!fromOperation)
      {
        // From the identity is to the identity, backwards.
        operations.push_back(BlendToIdentity(*toOperation, BlendingContext {1 - context.Progress}));
      }
      else
      {
        operations.push_back(Blend(fromOperation, *toOperation, context));
      }
    }
    return TransformOperations {krys::move(operations)};
  }

#pragma endregion
}
