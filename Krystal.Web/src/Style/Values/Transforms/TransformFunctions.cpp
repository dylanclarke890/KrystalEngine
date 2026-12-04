#include "Krystal.Web/Style/Values/Transforms/TransformFunctions.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/Point3.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Style/Values/Primitives/LengthWrapperBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesBlending.hpp"
#include "Krystal.Web/Style/Values/Primitives/NumericTypesEvaluation.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::style
{
  using namespace css::literals;

  namespace
  {
    using Type = TransformFunctionType;

    KRYS_NODISCARD constexpr bool IsTranslateFunctionType(Type type) noexcept
    {
      return type == Type::TranslateX || type == Type::TranslateY || type == Type::TranslateZ
             || type == Type::Translate || type == Type::Translate3D;
    }

    KRYS_NODISCARD constexpr bool IsScaleFunctionType(Type type) noexcept
    {
      return type == Type::ScaleX || type == Type::ScaleY || type == Type::ScaleZ || type == Type::Scale
             || type == Type::Scale3D;
    }

    KRYS_NODISCARD constexpr bool IsRotateFunctionType(Type type) noexcept
    {
      return type == Type::RotateX || type == Type::RotateY || type == Type::RotateZ || type == Type::Rotate
             || type == Type::Rotate3D;
    }

    KRYS_NODISCARD constexpr bool IsSkewFunctionType(Type type) noexcept
    {
      return type == Type::SkewX || type == Type::SkewY || type == Type::Skew;
    }

    /// @brief The type @p from and @p to blend into: @p to's if they're of the same type or @p from is the
    /// identity, else their shared primitive.
    KRYS_NODISCARD Maybe<Type> BlendedFunctionType(const TransformFunction *from,
                                                   const TransformFunction &to) noexcept
    {
      if (!from || from->GetType() == to.GetType())
      {
        return to.GetType();
      }
      return SharedPrimitiveType(to.PrimitiveType(), from->PrimitiveType());
    }

    /// @brief A scale factor blended: as other numbers when replacing, multiplied when added, and summed
    /// (less the identity's 1) when accumulated.
    KRYS_NODISCARD NumberOrPercentageResolvedToNumber<>
      BlendScaleFunctionFactor(NumberOrPercentageResolvedToNumber<> from,
                               NumberOrPercentageResolvedToNumber<> to,
                               const BlendingContext &context) noexcept
    {
      switch (context.CompositeOperation)
      {
        case CompositeOperation::Replace: return style::Blend(from, to, context);
        case CompositeOperation::Add:
          krys_debug_assert(context.Progress == 1);
          return NumberOrPercentageResolvedToNumber<> {from.Value.Value * to.Value.Value};
        case CompositeOperation::Accumulate:
          krys_debug_assert(context.Progress == 1);
          return NumberOrPercentageResolvedToNumber<> {from.Value.Value + to.Value.Value - 1};
      }
      krys_unreachable();
    }

    /// @brief @p from's matrix blended into @p to's.
    KRYS_NODISCARD TransformationMatrix BlendFunctionMatrices(TransformationMatrix from,
                                                              TransformationMatrix to,
                                                              const BlendingContext &context) noexcept
    {
      to.Blend(from, context.Progress, context.CompositeOperation);
      return to;
    }

    KRYS_NODISCARD MatrixFunction ToMatrixFunction(const TransformationMatrix &matrix) noexcept
    {
      return {matrix.A(), matrix.B(), matrix.C(), matrix.D(), matrix.E(), matrix.F()};
    }

    /// @brief The axis of @p rotation as a unit vector, or zero without one.
    KRYS_NODISCARD Point3F UnitRotationAxis(const RotateFunction &rotation) noexcept
    {
      if (const double length = std::hypot(rotation.X.Value, rotation.Y.Value, rotation.Z.Value))
      {
        return {static_cast<float>(rotation.X.Value / length), static_cast<float>(rotation.Y.Value / length),
                static_cast<float>(rotation.Z.Value / length)};
      }
      return {};
    }

    /// @brief Rotations blend by angle about a common axis; with different axes and both angles non-zero, as
    /// matrices, the result being converted back to an axis and angle.
    KRYS_NODISCARD TransformFunction BlendRotateFunctions(const RotateFunction *from,
                                                          const RotateFunction &to, Type type,
                                                          const BlendingContext &context) noexcept
    {
      const auto fromAngle = from ? from->Angle : style::Angle<> {0};
      const auto fromAxis = from ? UnitRotationAxis(*from) : Point3F(0, 0, 1);
      const auto toAxis = UnitRotationAxis(to);
      if (fromAngle.IsZero() || to.Angle.IsZero() || fromAxis == toAxis)
      {
        const auto axis = fromAngle.IsZero() && !to.Angle.IsZero() ? toAxis : fromAxis;
        return {RotateFunction {axis.X(), axis.Y(), axis.Z(), style::Blend(fromAngle, to.Angle, context)},
                type};
      }

      // Both angles are non-zero here, so there's a `from`.
      TransformationMatrix fromMatrix;
      fromMatrix.Rotate3d(from->X.Value, from->Y.Value, from->Z.Value, from->Angle.Value);
      TransformationMatrix toMatrix;
      toMatrix.Rotate3d(to.X.Value, to.Y.Value, to.Z.Value, to.Angle.Value);
      const auto blended = BlendFunctionMatrices(fromMatrix, toMatrix, context);
      TransformationMatrix::Decomposed4Type parts;
      if (!blended.Decompose4(parts))
      {
        return {context.Progress > 0.5 ? to : *from, Type::Rotate3D};
      }
      const auto &q = parts.Quaternion;
      const double length = std::hypot(q.x, q.y, q.z);
      if (length <= 0.00001)
      {
        return {RotateFunction {0, 0, 1, 0}, Type::Rotate3D};
      }
      return {RotateFunction {q.x / length, q.y / length, q.z / length, rad2deg(std::acos(q.w) * 2)},
              Type::Rotate3D};
    }

    /// @brief The distance @p perspective blends with, clamped to 1px as when drawn; null for none.
    KRYS_NODISCARD Maybe<float> BlendedPerspectiveDistance(const PerspectiveFunction &perspective) noexcept
    {
      return krys::SwitchOn(
        perspective.Distance, [](const css::keywords::None &) -> Maybe<float> { return null; },
        [](const Perspective::Length &length) -> Maybe<float>
        { return std::max(1.0f, length.UnresolvedValue()); });
    }

    /// @brief Perspectives blend through their inverses, as the matrices blending would; no perspective is
    /// an inverse of zero.
    KRYS_NODISCARD PerspectiveFunction BlendPerspectiveFunctions(const PerspectiveFunction *from,
                                                                 const PerspectiveFunction *to,
                                                                 const BlendingContext &context) noexcept
    {
      const auto inverse = [](const PerspectiveFunction *perspective)
      {
        const auto distance = perspective ? BlendedPerspectiveDistance(*perspective) : null;
        return distance ? 1.0 / *distance : 0.0;
      };
      const double blended = web::Blend(inverse(from), inverse(to), context);
      if (blended > 0 && std::isnormal(blended))
      {
        return {Perspective::Length {static_cast<float>(1 / blended)}};
      }
      return {css::keywords::None {}};
    }
  }

  TransformFunction::TransformFunction(TranslateFunction function, Type type) noexcept
      : _function(krys::move(function)), _type(type)
  {
    krys_assert(IsTranslateFunctionType(type));
  }

  TransformFunction::TransformFunction(ScaleFunction function, Type type) noexcept
      : _function(function), _type(type)
  {
    krys_assert(IsScaleFunctionType(type));
  }

  TransformFunction::TransformFunction(RotateFunction function, Type type) noexcept
      : _function(function), _type(type)
  {
    krys_assert(IsRotateFunctionType(type));
  }

  TransformFunction::TransformFunction(SkewFunction function, Type type) noexcept
      : _function(function), _type(type)
  {
    krys_assert(IsSkewFunctionType(type));
  }

  TransformFunction::TransformFunction(MatrixFunction function) noexcept
      : _function(function), _type(Type::Matrix)
  {
  }

  TransformFunction::TransformFunction(Matrix3DFunction function) noexcept
      : _function(krys::move(function)), _type(Type::Matrix3D)
  {
  }

  TransformFunction::TransformFunction(PerspectiveFunction function) noexcept
      : _function(function), _type(Type::Perspective)
  {
  }

  TransformFunctionType TransformFunction::PrimitiveType() const noexcept
  {
    if (const auto *translate = GetIf<TranslateFunction>())
    {
      return translate->Z.IsZero() ? Type::Translate : Type::Translate3D;
    }
    if (IsScaleFunctionType(_type))
    {
      return _type == Type::ScaleZ || _type == Type::Scale3D ? Type::Scale3D : Type::Scale;
    }
    if (IsRotateFunctionType(_type))
    {
      return _type == Type::Rotate ? Type::Rotate : Type::Rotate3D;
    }
    return _type;
  }

  bool TransformFunction::Is3DOperation() const noexcept
  {
    switch (_type)
    {
      case Type::ScaleZ:
      case Type::Scale3D:
      case Type::TranslateZ:
      case Type::Translate3D:
      case Type::RotateX:
      case Type::RotateY:
      case Type::Rotate3D:
      case Type::Matrix3D:
      case Type::Perspective: return true;
      default:                return false;
    }
  }

  bool TransformFunction::IsIdentity() const noexcept
  {
    return krys::SwitchOn(
      _function, [](const TranslateFunction &function)
      { return function.X.IsKnownZero() && function.Y.IsKnownZero() && function.Z.IsZero(); },
      [](const ScaleFunction &function) { return function.X == 1 && function.Y == 1 && function.Z == 1; },
      [](const RotateFunction &function) { return function.Angle.IsZero(); },
      [](const SkewFunction &function) { return function.AngleX.IsZero() && function.AngleY.IsZero(); },
      [](const MatrixFunction &function)
      {
        return function.A == 1 && function.B == 0 && function.C == 0 && function.D == 1 && function.E == 0
               && function.F == 0;
      },
      [](const Matrix3DFunction &function) { return function.Matrix().IsIdentity(); },
      [](const PerspectiveFunction &function) { return function.Distance.IsNone(); });
  }

  bool TransformFunction::IsAffectedByTransformOrigin() const noexcept
  {
    return !GetIf<TranslateFunction>() && !IsIdentity();
  }

  bool TransformFunction::IsRepresentableIn2D() const noexcept
  {
    return krys::SwitchOn(
      _function, [](const TranslateFunction &function) { return function.Z.IsZero(); },
      [](const ScaleFunction &function) { return function.Z == 1; }, [](const RotateFunction &function)
      { return (function.X.IsZero() && function.Y.IsZero()) || function.Angle.IsZero(); },
      [](const SkewFunction &) { return true; }, [](const MatrixFunction &) { return true; },
      [](const Matrix3DFunction &function) { return function.Matrix().IsAffine(); },
      [](const PerspectiveFunction &) { return false; });
  }

  TransformFunctionSizeDependencies TransformFunction::ComputeSizeDependencies() const noexcept
  {
    if (const auto *translate = GetIf<TranslateFunction>())
    {
      return {.IsWidthDependent = translate->X.IsPercent(), .IsHeightDependent = translate->Y.IsPercent()};
    }
    return {};
  }

  void TransformFunction::Apply(TransformationMatrix &matrix, const SizeF &borderBoxSize) const noexcept
  {
    krys::SwitchOn(
      _function,
      [&](const TranslateFunction &function)
      {
        matrix.Translate3d(Evaluate<float>(function.X, borderBoxSize.Width(), ZoomNeeded {}),
                           Evaluate<float>(function.Y, borderBoxSize.Height(), ZoomNeeded {}),
                           Evaluate<float>(function.Z, ZoomNeeded {}));
      },
      [&](const ScaleFunction &function)
      { matrix.Scale3d(function.X.Value.Value, function.Y.Value.Value, function.Z.Value.Value); },
      [&](const RotateFunction &function)
      {
        if (_type == Type::Rotate)
        {
          matrix.Rotate(function.Angle.Value);
        }
        else
        {
          matrix.Rotate3d(function.X.Value, function.Y.Value, function.Z.Value, function.Angle.Value);
        }
      },
      [&](const SkewFunction &function) { matrix.Skew(function.AngleX.Value, function.AngleY.Value); },
      [&](const MatrixFunction &function) { matrix.Multiply(function.Matrix()); },
      [&](const Matrix3DFunction &function) { matrix.Multiply(function.Matrix()); },
      [&](const PerspectiveFunction &function)
      {
        if (const auto distance = function.Distance.TryValue())
        {
          matrix.ApplyPerspective(std::max(1.0f, Evaluate<float>(*distance, ZoomNeeded {})));
        }
      });
  }

  TransformOperation TransformFunction::ToPlatform(const SizeF &borderBoxSize) const noexcept
  {
    return krys::SwitchOn(
      _function,
      [&](const TranslateFunction &function) -> TransformOperation
      {
        return {TranslateOperation {Evaluate<float>(function.X, borderBoxSize.Width(), ZoomNeeded {}),
                                    Evaluate<float>(function.Y, borderBoxSize.Height(), ZoomNeeded {}),
                                    Evaluate<float>(function.Z, ZoomNeeded {})},
                _type};
      },
      [&](const ScaleFunction &function) -> TransformOperation
      {
        return {ScaleOperation {function.X.Value.Value, function.Y.Value.Value, function.Z.Value.Value},
                _type};
      },
      [&](const RotateFunction &function) -> TransformOperation
      {
        return {RotateOperation {function.X.Value, function.Y.Value, function.Z.Value, function.Angle.Value},
                _type};
      },
      [&](const SkewFunction &function) -> TransformOperation
      { return {SkewOperation {function.AngleX.Value, function.AngleY.Value}, _type}; },
      [](const MatrixFunction &function) -> TransformOperation
      {
        return TransformOperation(MatrixOperation {function.A.Value, function.B.Value, function.C.Value,
                                                   function.D.Value, function.E.Value, function.F.Value});
      },
      [](const Matrix3DFunction &function) -> TransformOperation { return TransformOperation(function); },
      [](const PerspectiveFunction &function) -> TransformOperation
      {
        return TransformOperation(PerspectiveOperation {krys::SwitchOn(
          function.Distance, [](const css::keywords::None &) -> Maybe<float> { return null; },
          [](const Perspective::Length &length) -> Maybe<float>
          { return Evaluate<float>(length, ZoomNeeded {}); })});
      });
  }

  TransformFunction BlendTransformFunctions(const TransformFunction *from, const TransformFunction &to,
                                            const BlendingContext &context) noexcept
  {
    const auto type = BlendedFunctionType(from, to);
    if (!type)
    {
      return to;
    }
    // Functions with a shared primitive are of the same kind.
    const auto fromAs = [&]<typename T>(const T &)
    {
      return from ? from->GetIf<T>() : nullptr;
    };
    return krys::SwitchOn(
      to.GetFunction(),
      [&](const TranslateFunction &function) -> TransformFunction
      {
        const auto *start = fromAs(function);
        return {TranslateFunction {
                  style::Blend(start ? start->X : TranslateLengthPercentage {0_css_px}, function.X, context),
                  style::Blend(start ? start->Y : TranslateLengthPercentage {0_css_px}, function.Y, context),
                  style::Blend(start ? start->Z : style::Length<> {0_css_px}, function.Z, context)},
                *type};
      },
      [&](const ScaleFunction &function) -> TransformFunction
      {
        const auto start = fromAs(function) ? *fromAs(function) : ScaleFunction {};
        return {ScaleFunction {BlendScaleFunctionFactor(start.X, function.X, context),
                               BlendScaleFunctionFactor(start.Y, function.Y, context),
                               BlendScaleFunctionFactor(start.Z, function.Z, context)},
                *type};
      },
      [&](const RotateFunction &function) -> TransformFunction
      { return BlendRotateFunctions(fromAs(function), function, *type, context); },
      [&](const SkewFunction &function) -> TransformFunction
      {
        const auto start = fromAs(function) ? *fromAs(function) : SkewFunction {};
        return {SkewFunction {style::Blend(start.AngleX, function.AngleX, context),
                              style::Blend(start.AngleY, function.AngleY, context)},
                *type};
      },
      [&](const MatrixFunction &function) -> TransformFunction
      {
        const auto start = fromAs(function) ? fromAs(function)->Matrix() : TransformationMatrix();
        return TransformFunction(ToMatrixFunction(BlendFunctionMatrices(start, function.Matrix(), context)));
      },
      [&](const Matrix3DFunction &function) -> TransformFunction
      {
        const auto start = fromAs(function) ? fromAs(function)->Matrix() : TransformationMatrix();
        return TransformFunction(Matrix3DFunction(BlendFunctionMatrices(start, function.Matrix(), context)));
      },
      [&](const PerspectiveFunction &function) -> TransformFunction
      { return TransformFunction(BlendPerspectiveFunctions(fromAs(function), &function, context)); });
  }

  TransformFunction BlendTransformFunctionToIdentity(const TransformFunction &from,
                                                     const BlendingContext &context) noexcept
  {
    const auto type = from.GetType();
    return krys::SwitchOn(
      from.GetFunction(),
      [&](const TranslateFunction &function) -> TransformFunction
      {
        return {TranslateFunction {style::Blend(function.X, TranslateLengthPercentage {0_css_px}, context),
                                   style::Blend(function.Y, TranslateLengthPercentage {0_css_px}, context),
                                   style::Blend(function.Z, style::Length<> {0_css_px}, context)},
                type};
      },
      [&](const ScaleFunction &function) -> TransformFunction
      {
        return {ScaleFunction {BlendScaleFunctionFactor(function.X, 1.0, context),
                               BlendScaleFunctionFactor(function.Y, 1.0, context),
                               BlendScaleFunctionFactor(function.Z, 1.0, context)},
                type};
      },
      [&](const RotateFunction &function) -> TransformFunction
      {
        // Accumulating onto the identity leaves the rotation as it is.
        if (context.CompositeOperation == CompositeOperation::Accumulate)
        {
          return {function, type};
        }
        return {RotateFunction {function.X, function.Y, function.Z,
                                function.Angle.Value - function.Angle.Value * context.Progress},
                type};
      },
      [&](const SkewFunction &function) -> TransformFunction
      {
        return {SkewFunction {style::Blend(function.AngleX, style::Angle<> {0.0}, context),
                              style::Blend(function.AngleY, style::Angle<> {0.0}, context)},
                type};
      },
      [&](const MatrixFunction &function) -> TransformFunction
      { return TransformFunction(ToMatrixFunction(BlendFunctionMatrices(function.Matrix(), {}, context))); },
      [&](const Matrix3DFunction &function) -> TransformFunction
      { return TransformFunction(Matrix3DFunction(BlendFunctionMatrices(function.Matrix(), {}, context))); },
      [&](const PerspectiveFunction &function) -> TransformFunction
      { return TransformFunction(BlendPerspectiveFunctions(&function, nullptr, context)); });
  }
}
