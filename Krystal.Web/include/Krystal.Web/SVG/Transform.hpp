#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Point.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/SVG/SVGMatrix.hpp"

namespace krys::web::svg
{
  /// @brief The transform functions `SVGTransform` tells apart, in the order of its `SVG_TRANSFORM_*`
  /// constants; any other is unknown.
  /// @see https://svgwg.org/svg2-draft/coords.html#InterfaceSVGTransform
  enum class TransformType : uint8
  {
    Unknown,
    Matrix,
    Translate,
    Scale,
    Rotate,
    SkewX,
    SkewY,
  };

  consteval TransformType MaxEnumValue(TransformType) noexcept
  {
    return TransformType::SkewY;
  }

  /// @brief One transform function of a transform list: its type, the matrix object it keeps in step, and the
  /// angle and centre it was given.
  /// @note The matrix object is the one `SVGTransform.matrix` returns, so it's kept (and updated in place)
  /// when the value changes.
  /// @see https://svgwg.org/svg2-draft/coords.html#InterfaceSVGTransform
  class Transform
  {
  private:
    TransformType _type {TransformType::Unknown};
    Ref<SVGMatrix> _matrix;
    float _angle {0};
    PointF _rotationCenter;

  public:
    KRYS_NODISCARD static Transform Translation(SizeF delta) noexcept
    {
      return {TransformType::Translate, AffineTransform::CreateTranslation(delta)};
    }

    KRYS_NODISCARD static Transform Rotation(float angleInDegrees, PointF center) noexcept
    {
      Transform transform {TransformType::Rotate, AffineTransform::CreateRotation(angleInDegrees, center)};
      transform._angle = angleInDegrees;
      transform._rotationCenter = center;
      return transform;
    }

    KRYS_NODISCARD static Transform Scaling(SizeF scale) noexcept
    {
      return {TransformType::Scale, AffineTransform::CreateScale(scale)};
    }

    Transform(TransformType type = TransformType::Matrix, const AffineTransform &matrix = {}) noexcept
        : _type(type), _matrix(SVGMatrix::Create(matrix))
    {
    }

    /// @brief A transform keeping @p matrix as its matrix object.
    Transform(TransformType type, Ref<SVGMatrix> matrix, float angle, PointF rotationCenter) noexcept
        : _type(type), _matrix(krys::move(matrix)), _angle(angle), _rotationCenter(rotationCenter)
    {
    }

    /// @brief A copy with a matrix object of its own.
    Transform(const Transform &other) noexcept
        : _type(other._type), _matrix(SVGMatrix::Create(other._matrix->Value())), _angle(other._angle),
          _rotationCenter(other._rotationCenter)
    {
    }

    Transform(Transform &&other) noexcept = default;

    /// @brief Takes @p other's value, keeping this transform's matrix object.
    Transform &operator=(const Transform &other) noexcept
    {
      _type = other._type;
      _matrix->SetValue(other._matrix->Value());
      _angle = other._angle;
      _rotationCenter = other._rotationCenter;
      return *this;
    }

    KRYS_NODISCARD TransformType Type() const noexcept
    {
      return _type;
    }

    KRYS_NODISCARD SVGMatrix &Matrix() const noexcept
    {
      return *_matrix;
    }

    /// @brief The angle of a `rotate()`, `skewX()` or `skewY()`, in degrees; 0 for anything else.
    KRYS_NODISCARD float Angle() const noexcept
    {
      return _angle;
    }

    KRYS_NODISCARD PointF RotationCenter() const noexcept
    {
      return _rotationCenter;
    }

    KRYS_NODISCARD bool IsValid() const noexcept
    {
      return _type != TransformType::Unknown;
    }

    KRYS_NODISCARD PointF Translate() const noexcept
    {
      return PointF::NarrowPrecision(_matrix->E(), _matrix->F());
    }

    KRYS_NODISCARD SizeF Scale() const noexcept
    {
      return SizeF::NarrowPrecision(_matrix->A(), _matrix->D());
    }

    void SetMatrix(const AffineTransform &matrix) noexcept
    {
      Set(TransformType::Matrix, matrix);
    }

    /// @brief Makes the transform the `matrix()` its matrix object now holds, after that changed.
    void MatrixDidChange() noexcept
    {
      _type = TransformType::Matrix;
      _angle = 0;
      _rotationCenter = {};
    }

    void SetTranslate(float tx, float ty) noexcept
    {
      Set(TransformType::Translate, AffineTransform::CreateTranslation({tx, ty}));
    }

    void SetScale(float sx, float sy) noexcept
    {
      Set(TransformType::Scale, AffineTransform::CreateScale({sx, sy}));
    }

    void SetRotate(float angle, float cx, float cy) noexcept
    {
      Set(TransformType::Rotate, AffineTransform::CreateRotation(angle, {cx, cy}), angle, {cx, cy});
    }

    void SetSkewX(float angle) noexcept
    {
      AffineTransform matrix;
      matrix.SkewX(angle);
      Set(TransformType::SkewX, matrix, angle);
    }

    void SetSkewY(float angle) noexcept
    {
      AffineTransform matrix;
      matrix.SkewY(angle);
      Set(TransformType::SkewY, matrix, angle);
    }

    /// @brief Makes this transform the same as @p other, keeping its own matrix object.
    void SetFrom(const Transform &other) noexcept
    {
      Set(other._type, other._matrix->Value(), other._angle, other._rotationCenter);
    }

    /// @brief The transform function, as `transform` attributes serialise it: `translate(10 20)`.
    KRYS_NODISCARD DOMString ToString() const noexcept;

    /// @brief The start of @p type's function, up to its `(`; empty for an unknown one.
    KRYS_NODISCARD static utf8_stringview FunctionPrefix(TransformType type) noexcept;

  private:
    void Set(TransformType type, const AffineTransform &matrix, float angle = 0,
             PointF rotationCenter = {}) noexcept
    {
      _type = type;
      _matrix->Value() = matrix;
      _angle = angle;
      _rotationCenter = rotationCenter;
    }
  };

  /// @brief Parses the name of a transform function (`matrix`, `translate`, `scale`, `rotate`, `skewX` or
  /// `skewY`) at the start of @p buffer, and skips it.
  KRYS_NODISCARD Maybe<TransformType> ParseTransformType(DOMStringView &buffer) noexcept;

  /// @brief Parses transform functions from the start of @p buffer, separated by whitespace and at most one
  /// comma, up to anything that can't start one.
  /// @return The transforms, or null if one was in error or a comma followed the last.
  /// @see https://drafts.csswg.org/css-transforms-1/#svg-syntax
  KRYS_NODISCARD Maybe<List<Transform>> ParseTransforms(DOMStringView &buffer) noexcept;

  /// @brief Parses a `transform` attribute's value: a list of transform functions with optional whitespace
  /// around it.
  /// @see https://drafts.csswg.org/css-transforms-1/#svg-syntax
  KRYS_NODISCARD Maybe<List<Transform>> ParseTransformList(DOMStringView string) noexcept;
}
