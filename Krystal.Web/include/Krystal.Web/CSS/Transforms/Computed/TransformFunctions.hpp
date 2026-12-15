#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/Perspective.hpp"
#include "Krystal.Web/CSS/Transforms/Specified/Types/ScaleFactor.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentage.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/Number.hpp"
#include "Krystal.Web/Graphics/Transforms/TransformOperations.hpp"

namespace krys::web
{
  struct BlendingContext;
}

namespace krys::web::css::computed
{
  /// @brief Which transform function a value is; the same as the operation it resolves to.
  using TransformFunctionType = TransformOperationType;

  /// @brief Whether resolving a function needs the reference box's width or height.
  struct TransformFunctionSizeDependencies
  {
    bool IsWidthDependent = false;
    bool IsHeightDependent = false;
  };

  /// @brief A translation's x or y: a length, or a percentage of the reference box.
  using TranslateLengthPercentage = computed::LengthPercentage<>;

  /// @brief `translate()`, `translateX()`, `translateY()`, `translateZ()` and `translate3d()`.
  /// @see https://drafts.csswg.org/css-transforms-2/#funcdef-translate3d
  struct TranslateFunction
  {
    TranslateLengthPercentage X;
    TranslateLengthPercentage Y;
    computed::Length<> Z;

    KRYS_NODISCARD bool operator==(const TranslateFunction &) const noexcept = default;
  };

  /// @brief `scale()`, `scaleX()`, `scaleY()`, `scaleZ()` and `scale3d()`, percentages being factors.
  /// @see https://drafts.csswg.org/css-transforms-2/#funcdef-scale3d
  struct ScaleFunction
  {
    computed::NumberOrPercentageResolvedToNumber<> X {1};
    computed::NumberOrPercentageResolvedToNumber<> Y {1};
    computed::NumberOrPercentageResolvedToNumber<> Z {1};

    KRYS_NODISCARD bool operator==(const ScaleFunction &) const noexcept = default;
  };

  /// @brief `rotate()`, `rotateX()`, `rotateY()`, `rotateZ()` and `rotate3d()`: `Angle` about the axis
  /// (`X`, `Y`, `Z`).
  /// @see https://drafts.csswg.org/css-transforms-2/#funcdef-rotate3d
  struct RotateFunction
  {
    computed::Number<> X {0};
    computed::Number<> Y {0};
    computed::Number<> Z {1};
    computed::Angle<> Angle {0};

    KRYS_NODISCARD bool operator==(const RotateFunction &) const noexcept = default;
  };

  /// @brief `skew()`, `skewX()` and `skewY()`.
  /// @see https://drafts.csswg.org/css-transforms-1/#funcdef-transform-skew
  struct SkewFunction
  {
    computed::Angle<> AngleX {0};
    computed::Angle<> AngleY {0};

    KRYS_NODISCARD bool operator==(const SkewFunction &) const noexcept = default;
  };

  /// @brief `matrix(a, b, c, d, e, f)`.
  /// @see https://drafts.csswg.org/css-transforms-1/#funcdef-transform-matrix
  struct MatrixFunction
  {
    computed::Number<> A {1};
    computed::Number<> B {0};
    computed::Number<> C {0};
    computed::Number<> D {1};
    computed::Number<> E {0};
    computed::Number<> F {0};

    KRYS_NODISCARD bool operator==(const MatrixFunction &) const noexcept = default;

    KRYS_NODISCARD TransformationMatrix Matrix() const noexcept
    {
      return TransformationMatrix(A.Value, B.Value, C.Value, D.Value, E.Value, F.Value);
    }
  };

  /// @brief `matrix3d()`, its matrix on the heap as the platform operation's is.
  /// @see https://drafts.csswg.org/css-transforms-2/#funcdef-matrix3d
  using Matrix3DFunction = Matrix3DOperation;

  /// @brief `perspective()`, with a distance or `none`.
  /// @see https://drafts.csswg.org/css-transforms-2/#funcdef-perspective
  struct PerspectiveFunction
  {
    computed::Perspective Distance;

    KRYS_NODISCARD bool operator==(const PerspectiveFunction &) const noexcept = default;
  };

  /// @brief Any `<transform-function>`, as computed: its type and its function's values.
  /// @see https://drafts.csswg.org/css-transforms-1/#typedef-transform-function
  class TransformFunction
  {
  public:
    using Type = TransformFunctionType;
    using Function = Variant<TranslateFunction, ScaleFunction, RotateFunction, SkewFunction, MatrixFunction,
                             Matrix3DFunction, PerspectiveFunction>;

  private:
    Function _function;
    Type _type;

  public:
    /// @brief A translation of @p type: `TranslateX`, `TranslateY`, `TranslateZ`, `Translate` or
    /// `Translate3D`.
    TransformFunction(TranslateFunction function, Type type) noexcept;

    /// @brief A scale of @p type: `ScaleX`, `ScaleY`, `ScaleZ`, `Scale` or `Scale3D`.
    TransformFunction(ScaleFunction function, Type type) noexcept;

    /// @brief A rotation of @p type: `RotateX`, `RotateY`, `RotateZ`, `Rotate` (about z, in 2D) or
    /// `Rotate3D`.
    TransformFunction(RotateFunction function, Type type) noexcept;

    /// @brief A skew of @p type: `SkewX`, `SkewY` or `Skew`.
    TransformFunction(SkewFunction function, Type type) noexcept;

    explicit TransformFunction(MatrixFunction function) noexcept;

    explicit TransformFunction(Matrix3DFunction function) noexcept;

    explicit TransformFunction(PerspectiveFunction function) noexcept;

    KRYS_NODISCARD bool operator==(const TransformFunction &) const noexcept = default;

    KRYS_NODISCARD Type GetType() const noexcept
    {
      return _type;
    }

    /// @brief The primitive the function blends as: `Translate`/`Translate3D` for translations (3D when it
    /// moves along z), `Scale`/`Scale3D` and `Rotate`/`Rotate3D` by type, and the type itself otherwise.
    KRYS_NODISCARD Type PrimitiveType() const noexcept;

    KRYS_NODISCARD const Function &GetFunction() const noexcept KRYS_LIFETIME_BOUND
    {
      return _function;
    }

    /// @brief The function as a @p T, or null if it's another.
    template <typename T>
    KRYS_NODISCARD const T *GetIf() const noexcept KRYS_LIFETIME_BOUND
    {
      return std::get_if<T>(&_function);
    }

    /// @brief The function as a @p T, which it must be.
    template <typename T>
    KRYS_NODISCARD const T &Get() const noexcept KRYS_LIFETIME_BOUND
    {
      krys_debug_assert(GetIf<T>());
      return *GetIf<T>();
    }

    /// @brief Whether the type is one of the 3D functions, whatever its values.
    KRYS_NODISCARD bool Is3DOperation() const noexcept;

    /// @brief Whether the function, with its values, does nothing.
    KRYS_NODISCARD bool IsIdentity() const noexcept;

    /// @brief Whether `transform-origin` changes what the function does: whether it does anything but
    /// translate.
    KRYS_NODISCARD bool IsAffectedByTransformOrigin() const noexcept;

    /// @brief Whether the function, with its values, is a 2D transform.
    KRYS_NODISCARD bool IsRepresentableIn2D() const noexcept;

    KRYS_NODISCARD TransformFunctionSizeDependencies ComputeSizeDependencies() const noexcept;

    /// @brief Multiplies @p matrix by the function's, percentages resolved against @p borderBoxSize and
    /// lengths used at @p zoom.
    void Apply(TransformationMatrix &matrix, const SizeF &borderBoxSize, ZoomFactor zoom) const noexcept;

    /// @brief The operation the function resolves to, percentages resolved against @p borderBoxSize and
    /// lengths used at @p zoom.
    KRYS_NODISCARD TransformOperation ToPlatform(const SizeF &borderBoxSize, ZoomFactor zoom) const noexcept;
  };
}

namespace krys::web::css
{
  /// @brief @p from blended into @p to, @p from being the identity when null; @p to when they don't share a
  /// primitive. The result is of their shared primitive's type, or of @p to's when they're of the same type.
  /// @see https://drafts.csswg.org/css-transforms-2/#interpolation-of-transform-functions
  KRYS_NODISCARD computed::TransformFunction BlendTransformFunctions(const computed::TransformFunction *from,
                                                                     const computed::TransformFunction &to,
                                                                     const BlendingContext &context) noexcept;

  /// @brief @p from blended into the identity, keeping its type.
  KRYS_NODISCARD computed::TransformFunction
    BlendTransformFunctionToIdentity(const computed::TransformFunction &from,
                                     const BlendingContext &context) noexcept;
}

namespace krys::web::css
{
  template <>
  struct ComputedNumericMapping<specified::ScaleFactor>
  {
    using type = computed::NumberOrPercentageResolvedToNumber<>;
  };
}
