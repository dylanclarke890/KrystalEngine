#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"

namespace krys::web
{
  struct BlendingContext;

  /// @brief Which transform function an operation came from. Functions that blend with each other directly
  /// share a primitive: `translate()` for the 2D translations, `translate3d()` for any with a z, and the
  /// same for scales and rotations.
  /// @see https://drafts.csswg.org/css-transforms-2/#interpolation-of-transform-functions
  enum class TransformOperationType : uint8
  {
    ScaleX,
    ScaleY,
    Scale,
    TranslateX,
    TranslateY,
    Translate,
    RotateX,
    RotateY,
    Rotate,
    SkewX,
    SkewY,
    Skew,
    Matrix,
    ScaleZ,
    Scale3D,
    TranslateZ,
    Translate3D,
    RotateZ,
    Rotate3D,
    Matrix3D,
    Perspective,
  };

  consteval TransformOperationType MaxEnumValue(TransformOperationType) noexcept
  {
    return TransformOperationType::Perspective;
  }

  /// @brief The primitive operations of primitives @p a and @p b both blend as: the same one, or the 3D one
  /// when they're the 2D and 3D forms of one; null when they don't share one.
  KRYS_NODISCARD Maybe<TransformOperationType> SharedPrimitiveType(TransformOperationType a,
                                                                   TransformOperationType b) noexcept;

  /// @brief A translation, in pixels.
  struct TranslateOperation
  {
    float X {0};
    float Y {0};
    float Z {0};

    KRYS_NODISCARD bool operator==(const TranslateOperation &) const noexcept = default;
  };

  /// @brief A scale by a factor along each axis.
  struct ScaleOperation
  {
    double X {1};
    double Y {1};
    double Z {1};

    KRYS_NODISCARD bool operator==(const ScaleOperation &) const noexcept = default;
  };

  /// @brief A rotation by `Angle` degrees about the axis (`X`, `Y`, `Z`), which needn't be normalised.
  struct RotateOperation
  {
    double X {0};
    double Y {0};
    double Z {1};
    double Angle {0};

    KRYS_NODISCARD bool operator==(const RotateOperation &) const noexcept = default;
  };

  /// @brief A skew by an angle along each axis, in degrees.
  struct SkewOperation
  {
    double AngleX {0};
    double AngleY {0};

    KRYS_NODISCARD bool operator==(const SkewOperation &) const noexcept = default;
  };

  /// @brief A 2D matrix, `matrix(a, b, c, d, e, f)`.
  struct MatrixOperation
  {
    double A {1};
    double B {0};
    double C {0};
    double D {1};
    double E {0};
    double F {0};

    KRYS_NODISCARD bool operator==(const MatrixOperation &) const noexcept = default;

    KRYS_NODISCARD TransformationMatrix Matrix() const noexcept
    {
      return TransformationMatrix(A, B, C, D, E, F);
    }
  };

  /// @brief A 4x4 matrix, kept on the heap so the other operations stay small.
  class Matrix3DOperation
  {
  private:
    UniquePtr<TransformationMatrix> _matrix;

  public:
    explicit Matrix3DOperation(const TransformationMatrix &matrix) noexcept;

    Matrix3DOperation(const Matrix3DOperation &other) noexcept;

    Matrix3DOperation(Matrix3DOperation &&) noexcept = default;

    Matrix3DOperation &operator=(const Matrix3DOperation &other) noexcept;

    Matrix3DOperation &operator=(Matrix3DOperation &&) noexcept = default;

    ~Matrix3DOperation() noexcept;

    KRYS_NODISCARD bool operator==(const Matrix3DOperation &other) const noexcept;

    KRYS_NODISCARD const TransformationMatrix &Matrix() const noexcept KRYS_LIFETIME_BOUND
    {
      return *_matrix;
    }
  };

  /// @brief A perspective with its distance in pixels, or none (`perspective(none)`, the identity).
  struct PerspectiveOperation
  {
    Maybe<float> Distance;

    KRYS_NODISCARD bool operator==(const PerspectiveOperation &) const noexcept = default;

    /// @brief The distance drawn with: at least 1px, as smaller ones misbehave.
    /// @see https://drafts.csswg.org/css-transforms-2/#perspective-property
    KRYS_NODISCARD Maybe<float> UsedDistance() const noexcept;
  };

  /// @brief One resolved transform function: its type and its operation, with lengths in pixels.
  class TransformOperation
  {
  public:
    using Type = TransformOperationType;
    using Operation = Variant<TranslateOperation, ScaleOperation, RotateOperation, SkewOperation,
                              MatrixOperation, Matrix3DOperation, PerspectiveOperation>;

  private:
    Operation _operation;
    Type _type;

  public:
    /// @brief A translation of @p type: `TranslateX`, `TranslateY`, `TranslateZ`, `Translate` or
    /// `Translate3D`.
    TransformOperation(TranslateOperation operation, Type type) noexcept;

    /// @brief A scale of @p type: `ScaleX`, `ScaleY`, `ScaleZ`, `Scale` or `Scale3D`.
    TransformOperation(ScaleOperation operation, Type type) noexcept;

    /// @brief A rotation of @p type: `RotateX`, `RotateY`, `RotateZ`, `Rotate` (about z, in 2D) or
    /// `Rotate3D`.
    TransformOperation(RotateOperation operation, Type type) noexcept;

    /// @brief A skew of @p type: `SkewX`, `SkewY` or `Skew`.
    TransformOperation(SkewOperation operation, Type type) noexcept;

    explicit TransformOperation(MatrixOperation operation) noexcept;

    explicit TransformOperation(Matrix3DOperation operation) noexcept;

    explicit TransformOperation(PerspectiveOperation operation) noexcept;

    KRYS_NODISCARD bool operator==(const TransformOperation &) const noexcept = default;

    KRYS_NODISCARD Type GetType() const noexcept
    {
      return _type;
    }

    /// @brief The primitive the operation blends as: `Translate`/`Translate3D` for translations (3D when it
    /// moves along z), `Scale`/`Scale3D` and `Rotate`/`Rotate3D` by type, and the type itself otherwise.
    KRYS_NODISCARD Type PrimitiveType() const noexcept;

    KRYS_NODISCARD const Operation &GetOperation() const noexcept KRYS_LIFETIME_BOUND
    {
      return _operation;
    }

    /// @brief The operation as a @p T, or null if it's another.
    template <typename T>
    KRYS_NODISCARD const T *GetIf() const noexcept KRYS_LIFETIME_BOUND
    {
      return std::get_if<T>(&_operation);
    }

    /// @brief Multiplies @p matrix by the operation's.
    void Apply(TransformationMatrix &matrix) const noexcept;
  };

  /// @brief @p from blended into @p to, @p from being the identity when null; @p to when they don't share a
  /// primitive. The result is of their shared primitive's type, or of @p to's when they're of the same type.
  KRYS_NODISCARD TransformOperation Blend(const TransformOperation *from, const TransformOperation &to,
                                          const BlendingContext &context) noexcept;

  /// @brief @p from blended into the identity, keeping its type.
  KRYS_NODISCARD TransformOperation BlendToIdentity(const TransformOperation &from,
                                                    const BlendingContext &context) noexcept;

  /// @brief A list of transform operations, applied in order.
  class TransformOperations
  {
  public:
    using const_iterator = List<TransformOperation>::const_iterator;
    using value_type = TransformOperation;

  private:
    List<TransformOperation> _operations;

  public:
    TransformOperations() noexcept = default;

    explicit TransformOperations(TransformOperation operation) noexcept;

    explicit TransformOperations(List<TransformOperation> operations) noexcept;

    KRYS_NODISCARD bool operator==(const TransformOperations &) const noexcept = default;

    KRYS_NODISCARD const_iterator begin() const noexcept KRYS_LIFETIME_BOUND
    {
      return _operations.begin();
    }

    KRYS_NODISCARD const_iterator end() const noexcept KRYS_LIFETIME_BOUND
    {
      return _operations.end();
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return _operations.empty();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return _operations.size();
    }

    KRYS_NODISCARD const TransformOperation &operator[](size_t index) const noexcept KRYS_LIFETIME_BOUND
    {
      return _operations[index];
    }

    /// @brief Multiplies @p matrix by the operations' from index @p start on.
    void Apply(TransformationMatrix &matrix, size_t start = 0) const noexcept;

    KRYS_NODISCARD bool HasTransformOfType(TransformOperationType type) const noexcept;

    /// @brief Whether the operations together can be inverted.
    KRYS_NODISCARD bool IsInvertible() const noexcept;

    /// @brief Whether the operations include a matrix and together can't be inverted, so they only blend
    /// discretely.
    KRYS_NODISCARD bool ContainsNonInvertibleMatrix() const noexcept;
  };

  /// @brief @p from's operations blended into @p to's, pair by pair while they share primitives, the
  /// shorter list's missing ones being the identity; from the first pair that doesn't, the rest of both as
  /// one blended matrix. Lists with a non-invertible matrix blend discretely, as one matrix.
  /// @see https://drafts.csswg.org/css-transforms-2/#interpolation-of-transforms
  KRYS_NODISCARD TransformOperations Blend(const TransformOperations &from, const TransformOperations &to,
                                           const BlendingContext &context) noexcept;
}
