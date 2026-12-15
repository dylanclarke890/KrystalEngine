#include "Krystal.Web/Css/Transforms/Computed/TransformFunctions.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Visitor.hpp"
#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Maths/Geometry/Point3.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/Css/Values/Computed/Numbers/NumberEvaluation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include <algorithm>
#include <cmath>

namespace krys::web::css
{
  using namespace literals;

  namespace
  {
    using Type = computed::TransformFunctionType;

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
    KRYS_NODISCARD Maybe<Type> BlendedFunctionType(const computed::TransformFunction *from,
                                                   const computed::TransformFunction &to) noexcept
    {
      if (!from || from->GetType() == to.GetType())
      {
        return to.GetType();
      }
      return SharedPrimitiveType(to.PrimitiveType(), from->PrimitiveType());
    }

    /// @brief A scale factor blended: as other numbers when replacing, multiplied when added, and summed
    /// (less the identity's 1) when accumulated.
    KRYS_NODISCARD computed::NumberOrPercentageResolvedToNumber<>
      BlendScaleFunctionFactor(computed::NumberOrPercentageResolvedToNumber<> from,
                               computed::NumberOrPercentageResolvedToNumber<> to,
                               const BlendingContext &context) noexcept
    {
      switch (context.CompositeOperation)
      {
        case CompositeOperation::Replace: return Blend(from, to, context);
        case CompositeOperation::Add:
          krys_debug_assert(context.Progress == 1);
          return computed::NumberOrPercentageResolvedToNumber<> {from.Value.Value * to.Value.Value};
        case CompositeOperation::Accumulate:
          krys_debug_assert(context.Progress == 1);
          return computed::NumberOrPercentageResolvedToNumber<> {from.Value.Value + to.Value.Value - 1};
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

    KRYS_NODISCARD computed::MatrixFunction ToMatrixFunction(const TransformationMatrix &matrix) noexcept
    {
      return {matrix.A(), matrix.B(), matrix.C(), matrix.D(), matrix.E(), matrix.F()};
    }

    /// @brief The axis of @p rotation as a unit vector, or zero without one.
    KRYS_NODISCARD Point3F UnitRotationAxis(const computed::RotateFunction &rotation) noexcept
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
    KRYS_NODISCARD computed::TransformFunction BlendRotateFunctions(const computed::RotateFunction *from,
                                                                    const computed::RotateFunction &to,
                                                                    Type type,
                                                                    const BlendingContext &context) noexcept
    {
      const auto fromAngle = from ? from->Angle : computed::Angle<> {0};
      const auto fromAxis = from ? UnitRotationAxis(*from) : Point3F(0, 0, 1);
      const auto toAxis = UnitRotationAxis(to);
      if (fromAngle.IsZero() || to.Angle.IsZero() || fromAxis == toAxis)
      {
        const auto axis = fromAngle.IsZero() && !to.Angle.IsZero() ? toAxis : fromAxis;
        return {computed::RotateFunction {axis.X(), axis.Y(), axis.Z(), Blend(fromAngle, to.Angle, context)},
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
        return {computed::RotateFunction {0, 0, 1, 0}, Type::Rotate3D};
      }
      return {
        computed::RotateFunction {q.x / length, q.y / length, q.z / length, rad2deg(std::acos(q.w) * 2)},
        Type::Rotate3D};
    }

    /// @brief The distance @p perspective blends with, clamped to 1px as when drawn; null for none.
    KRYS_NODISCARD Maybe<float>
      BlendedPerspectiveDistance(const computed::PerspectiveFunction &perspective) noexcept
    {
      return krys::SwitchOn(
        perspective.Distance, [](const keywords::None &) -> Maybe<float> { return null; },
        [](const computed::Perspective::Length &length) -> Maybe<float>
        { return std::max(1.0f, length.UnresolvedValue()); });
    }

    /// @brief Perspectives blend through their inverses, as the matrices blending would; no perspective is
    /// an inverse of zero.
    KRYS_NODISCARD computed::PerspectiveFunction
      BlendPerspectiveFunctions(const computed::PerspectiveFunction *from,
                                const computed::PerspectiveFunction *to,
                                const BlendingContext &context) noexcept
    {
      const auto inverse = [](const computed::PerspectiveFunction *perspective)
      {
        const auto distance = perspective ? BlendedPerspectiveDistance(*perspective) : null;
        return distance ? 1.0 / *distance : 0.0;
      };
      const double blended = web::Blend(inverse(from), inverse(to), context);
      if (blended > 0 && std::isnormal(blended))
      {
        return {computed::Perspective::Length {static_cast<float>(1 / blended)}};
      }
      return {keywords::None {}};
    }
  }

  computed::TransformFunction BlendTransformFunctions(const computed::TransformFunction *from,
                                                      const computed::TransformFunction &to,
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
      [&](const computed::TranslateFunction &function) -> computed::TransformFunction
      {
        const auto *start = fromAs(function);
        return {
          computed::TranslateFunction {
            Blend(start ? start->X : computed::TranslateLengthPercentage {0_css_px}, function.X, context),
            Blend(start ? start->Y : computed::TranslateLengthPercentage {0_css_px}, function.Y, context),
            Blend(start ? start->Z : computed::Length<> {0_css_px}, function.Z, context)},
          *type};
      },
      [&](const computed::ScaleFunction &function) -> computed::TransformFunction
      {
        const auto start = fromAs(function) ? *fromAs(function) : computed::ScaleFunction {};
        return {computed::ScaleFunction {BlendScaleFunctionFactor(start.X, function.X, context),
                                         BlendScaleFunctionFactor(start.Y, function.Y, context),
                                         BlendScaleFunctionFactor(start.Z, function.Z, context)},
                *type};
      },
      [&](const computed::RotateFunction &function) -> computed::TransformFunction
      { return BlendRotateFunctions(fromAs(function), function, *type, context); },
      [&](const computed::SkewFunction &function) -> computed::TransformFunction
      {
        const auto start = fromAs(function) ? *fromAs(function) : computed::SkewFunction {};
        return {computed::SkewFunction {Blend(start.AngleX, function.AngleX, context),
                                        Blend(start.AngleY, function.AngleY, context)},
                *type};
      },
      [&](const computed::MatrixFunction &function) -> computed::TransformFunction
      {
        const auto start = fromAs(function) ? fromAs(function)->Matrix() : TransformationMatrix();
        return computed::TransformFunction(
          ToMatrixFunction(BlendFunctionMatrices(start, function.Matrix(), context)));
      },
      [&](const computed::Matrix3DFunction &function) -> computed::TransformFunction
      {
        const auto start = fromAs(function) ? fromAs(function)->Matrix() : TransformationMatrix();
        return computed::TransformFunction(
          computed::Matrix3DFunction(BlendFunctionMatrices(start, function.Matrix(), context)));
      },
      [&](const computed::PerspectiveFunction &function) -> computed::TransformFunction
      {
        return computed::TransformFunction(BlendPerspectiveFunctions(fromAs(function), &function, context));
      });
  }

  computed::TransformFunction BlendTransformFunctionToIdentity(const computed::TransformFunction &from,
                                                               const BlendingContext &context) noexcept
  {
    const auto type = from.GetType();
    return krys::SwitchOn(
      from.GetFunction(),
      [&](const computed::TranslateFunction &function) -> computed::TransformFunction
      {
        return {computed::TranslateFunction {
                  Blend(function.X, computed::TranslateLengthPercentage {0_css_px}, context),
                  Blend(function.Y, computed::TranslateLengthPercentage {0_css_px}, context),
                  Blend(function.Z, computed::Length<> {0_css_px}, context)},
                type};
      },
      [&](const computed::ScaleFunction &function) -> computed::TransformFunction
      {
        return {computed::ScaleFunction {BlendScaleFunctionFactor(function.X, 1.0, context),
                                         BlendScaleFunctionFactor(function.Y, 1.0, context),
                                         BlendScaleFunctionFactor(function.Z, 1.0, context)},
                type};
      },
      [&](const computed::RotateFunction &function) -> computed::TransformFunction
      {
        // Accumulating onto the identity leaves the rotation as it is.
        if (context.CompositeOperation == CompositeOperation::Accumulate)
        {
          return {function, type};
        }
        return {computed::RotateFunction {function.X, function.Y, function.Z,
                                          function.Angle.Value - function.Angle.Value * context.Progress},
                type};
      },
      [&](const computed::SkewFunction &function) -> computed::TransformFunction
      {
        return {computed::SkewFunction {Blend(function.AngleX, computed::Angle<> {0.0}, context),
                                        Blend(function.AngleY, computed::Angle<> {0.0}, context)},
                type};
      },
      [&](const computed::MatrixFunction &function) -> computed::TransformFunction
      {
        return computed::TransformFunction(
          ToMatrixFunction(BlendFunctionMatrices(function.Matrix(), {}, context)));
      },
      [&](const computed::Matrix3DFunction &function) -> computed::TransformFunction
      {
        return computed::TransformFunction(
          computed::Matrix3DFunction(BlendFunctionMatrices(function.Matrix(), {}, context)));
      },
      [&](const computed::PerspectiveFunction &function) -> computed::TransformFunction
      { return computed::TransformFunction(BlendPerspectiveFunctions(&function, nullptr, context)); });
  }
}

namespace krys::web::css::computed
{
  computed::TransformFunction::TransformFunction(computed::TranslateFunction function, Type type) noexcept
      : _function(krys::move(function)), _type(type)
  {
    krys_assert(css::IsTranslateFunctionType(type));
  }

  computed::TransformFunction::TransformFunction(computed::ScaleFunction function, Type type) noexcept
      : _function(function), _type(type)
  {
    krys_assert(css::IsScaleFunctionType(type));
  }

  computed::TransformFunction::TransformFunction(computed::RotateFunction function, Type type) noexcept
      : _function(function), _type(type)
  {
    krys_assert(css::IsRotateFunctionType(type));
  }

  computed::TransformFunction::TransformFunction(computed::SkewFunction function, Type type) noexcept
      : _function(function), _type(type)
  {
    krys_assert(css::IsSkewFunctionType(type));
  }

  computed::TransformFunction::TransformFunction(computed::MatrixFunction function) noexcept
      : _function(function), _type(Type::Matrix)
  {
  }

  computed::TransformFunction::TransformFunction(computed::Matrix3DFunction function) noexcept
      : _function(krys::move(function)), _type(Type::Matrix3D)
  {
  }

  computed::TransformFunction::TransformFunction(computed::PerspectiveFunction function) noexcept
      : _function(function), _type(Type::Perspective)
  {
  }

  computed::TransformFunctionType computed::TransformFunction::PrimitiveType() const noexcept
  {
    if (const auto *translate = GetIf<computed::TranslateFunction>())
    {
      return translate->Z.IsZero() ? Type::Translate : Type::Translate3D;
    }
    if (css::IsScaleFunctionType(_type))
    {
      return _type == Type::ScaleZ || _type == Type::Scale3D ? Type::Scale3D : Type::Scale;
    }
    if (css::IsRotateFunctionType(_type))
    {
      return _type == Type::Rotate ? Type::Rotate : Type::Rotate3D;
    }
    return _type;
  }

  bool computed::TransformFunction::Is3DOperation() const noexcept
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

  bool computed::TransformFunction::IsIdentity() const noexcept
  {
    return krys::SwitchOn(
      _function, [](const computed::TranslateFunction &function)
      { return function.X.IsKnownZero() && function.Y.IsKnownZero() && function.Z.IsZero(); },
      [](const computed::ScaleFunction &function)
      { return function.X == 1 && function.Y == 1 && function.Z == 1; },
      [](const computed::RotateFunction &function) { return function.Angle.IsZero(); },
      [](const computed::SkewFunction &function)
      { return function.AngleX.IsZero() && function.AngleY.IsZero(); },
      [](const computed::MatrixFunction &function)
      {
        return function.A == 1 && function.B == 0 && function.C == 0 && function.D == 1 && function.E == 0
               && function.F == 0;
      },
      [](const computed::Matrix3DFunction &function) { return function.Matrix().IsIdentity(); },
      [](const computed::PerspectiveFunction &function) { return function.Distance.IsNone(); });
  }

  bool computed::TransformFunction::IsAffectedByTransformOrigin() const noexcept
  {
    return !GetIf<computed::TranslateFunction>() && !IsIdentity();
  }

  bool computed::TransformFunction::IsRepresentableIn2D() const noexcept
  {
    return krys::SwitchOn(
      _function, [](const computed::TranslateFunction &function) { return function.Z.IsZero(); },
      [](const computed::ScaleFunction &function) { return function.Z == 1; },
      [](const computed::RotateFunction &function)
      { return (function.X.IsZero() && function.Y.IsZero()) || function.Angle.IsZero(); },
      [](const computed::SkewFunction &) { return true; },
      [](const computed::MatrixFunction &) { return true; }, [](const computed::Matrix3DFunction &function)
      { return function.Matrix().IsAffine(); }, [](const computed::PerspectiveFunction &) { return false; });
  }

  computed::TransformFunctionSizeDependencies
    computed::TransformFunction::ComputeSizeDependencies() const noexcept
  {
    if (const auto *translate = GetIf<computed::TranslateFunction>())
    {
      return {.IsWidthDependent = translate->X.IsPercent(), .IsHeightDependent = translate->Y.IsPercent()};
    }
    return {};
  }

  void computed::TransformFunction::Apply(TransformationMatrix &matrix, const SizeF &borderBoxSize,
                                          ZoomFactor zoom) const noexcept
  {
    krys::SwitchOn(
      _function,
      [&](const computed::TranslateFunction &function)
      {
        matrix.Translate3d(css::ToUsed<float>(function.X, borderBoxSize.Width(), zoom),
                           css::ToUsed<float>(function.Y, borderBoxSize.Height(), zoom),
                           css::ToUsed<float>(function.Z, zoom));
      },
      [&](const computed::ScaleFunction &function)
      { matrix.Scale3d(function.X.Value.Value, function.Y.Value.Value, function.Z.Value.Value); },
      [&](const computed::RotateFunction &function)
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
      [&](const computed::SkewFunction &function)
      { matrix.Skew(function.AngleX.Value, function.AngleY.Value); },
      [&](const computed::MatrixFunction &function) { matrix.Multiply(function.Matrix().Zoom(zoom.Value)); },
      [&](const computed::Matrix3DFunction &function)
      { matrix.Multiply(TransformationMatrix(function.Matrix()).Zoom(zoom.Value)); },
      [&](const computed::PerspectiveFunction &function)
      {
        if (const auto distance = function.Distance.TryValue())
        {
          matrix.ApplyPerspective(std::max(1.0f, css::ToUsed<float>(*distance, zoom)));
        }
      });
  }

  TransformOperation computed::TransformFunction::ToPlatform(const SizeF &borderBoxSize,
                                                             ZoomFactor zoom) const noexcept
  {
    return krys::SwitchOn(
      _function,
      [&](const computed::TranslateFunction &function) -> TransformOperation
      {
        return {TranslateOperation {css::ToUsed<float>(function.X, borderBoxSize.Width(), zoom),
                                    css::ToUsed<float>(function.Y, borderBoxSize.Height(), zoom),
                                    css::ToUsed<float>(function.Z, zoom)},
                _type};
      },
      [&](const computed::ScaleFunction &function) -> TransformOperation
      {
        return {ScaleOperation {function.X.Value.Value, function.Y.Value.Value, function.Z.Value.Value},
                _type};
      },
      [&](const computed::RotateFunction &function) -> TransformOperation
      {
        return {RotateOperation {function.X.Value, function.Y.Value, function.Z.Value, function.Angle.Value},
                _type};
      },
      [&](const computed::SkewFunction &function) -> TransformOperation
      { return {SkewOperation {function.AngleX.Value, function.AngleY.Value}, _type}; },
      [&](const computed::MatrixFunction &function) -> TransformOperation
      {
        return TransformOperation(MatrixOperation {function.A.Value, function.B.Value, function.C.Value,
                                                   function.D.Value, function.E.Value * zoom.Value,
                                                   function.F.Value * zoom.Value});
      },
      [&](const computed::Matrix3DFunction &function) -> TransformOperation
      {
        return TransformOperation(
          Matrix3DOperation(TransformationMatrix(function.Matrix()).Zoom(zoom.Value)));
      },
      [&](const computed::PerspectiveFunction &function) -> TransformOperation
      {
        return TransformOperation(PerspectiveOperation {krys::SwitchOn(
          function.Distance, [](const keywords::None &) -> Maybe<float> { return null; },
          [&](const computed::Perspective::Length &length) -> Maybe<float>
          { return css::ToUsed<float>(length, zoom); })});
      });
  }
}
