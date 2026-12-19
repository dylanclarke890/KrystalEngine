#pragma once

#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/Geometry/DOMMatrix2DInit.hpp"
#include "Krystal.Web/SVG/Properties/ValueProperty.hpp"
#include "Krystal.Web/SVG/SVGMatrix.hpp"
#include "Krystal.Web/SVG/Transform.hpp"

namespace krys::web
{
  /// @brief One transform function exposed to the DOM, detached or reflecting an item of a transform list,
  /// with the matrix object it keeps in step.
  /// @see https://svgwg.org/svg2-draft/coords.html#InterfaceSVGTransform
  class SVGTransform : public svg::ValueProperty<svg::Transform>, public svg::PropertyOwner
  {
    using Base = svg::ValueProperty<svg::Transform>;

  public:
    enum : uint16
    {
      SVG_TRANSFORM_UNKNOWN = static_cast<uint16>(svg::TransformType::Unknown),
      SVG_TRANSFORM_MATRIX = static_cast<uint16>(svg::TransformType::Matrix),
      SVG_TRANSFORM_TRANSLATE = static_cast<uint16>(svg::TransformType::Translate),
      SVG_TRANSFORM_SCALE = static_cast<uint16>(svg::TransformType::Scale),
      SVG_TRANSFORM_ROTATE = static_cast<uint16>(svg::TransformType::Rotate),
      SVG_TRANSFORM_SKEWX = static_cast<uint16>(svg::TransformType::SkewX),
      SVG_TRANSFORM_SKEWY = static_cast<uint16>(svg::TransformType::SkewY),
    };

    KRYS_NODISCARD static Ref<SVGTransform> Create(svg::TransformType type) noexcept
    {
      return AdoptRef(*new SVGTransform(type));
    }

    KRYS_NODISCARD static Ref<SVGTransform> Create(const AffineTransform &matrix = {}) noexcept
    {
      return AdoptRef(*new SVGTransform(svg::TransformType::Matrix, matrix));
    }

    KRYS_NODISCARD static Ref<SVGTransform> Create(const svg::Transform &value) noexcept
    {
      return AdoptRef(
        *new SVGTransform(value.Type(), value.Matrix().Value(), value.Angle(), value.RotationCenter()));
    }

    KRYS_NODISCARD static Ref<SVGTransform> Create(svg::Transform &&value) noexcept
    {
      return AdoptRef(*new SVGTransform(krys::move(value)));
    }

    ~SVGTransform() noexcept override
    {
      _value.Matrix().Detach();
    }

    KRYS_NODISCARD Ref<SVGTransform> Clone() const noexcept
    {
      return Create(_value);
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__type
    KRYS_NODISCARD uint16 Type() const noexcept
    {
      // 1. If the SVGTransform's value is a matrix(…), translate(…), scale(…), rotate(…), skewX(…) or
      //    skewY(…) function, then return the corresponding constant value from the transform type table
      //    above.
      // 2. Otherwise, return SVG_TRANSFORM_UNKNOWN.
      return static_cast<uint16>(_value.Type());
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__angle
    KRYS_NODISCARD float Angle() const noexcept
    {
      // 1. If the SVGTransform object's value is a rotate(…), skewX(…) or skewY(…) function, return its angle
      //    argument in degrees.
      // 2. Otherwise, return 0.
      return _value.Angle();
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__matrix
    KRYS_NODISCARD SVGMatrix &Matrix() const noexcept
    {
      return _value.Matrix();
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__setMatrix
    ExceptionOr<void> SetMatrix(DOMMatrix2DInit matrix) noexcept;

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__setTranslate
    ExceptionOr<void> SetTranslate(float tx, float ty) noexcept
    {
      return SetFunction([&] { _value.SetTranslate(tx, ty); });
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__setScale
    ExceptionOr<void> SetScale(float sx, float sy) noexcept
    {
      return SetFunction([&] { _value.SetScale(sx, sy); });
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__setRotate
    ExceptionOr<void> SetRotate(float angle, float cx, float cy) noexcept
    {
      return SetFunction([&] { _value.SetRotate(angle, cx, cy); });
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__setSkewX
    ExceptionOr<void> SetSkewX(float angle) noexcept
    {
      return SetFunction([&] { _value.SetSkewX(angle); });
    }

    /// @see https://svgwg.org/svg2-draft/coords.html#__svg__SVGTransform__setSkewY
    ExceptionOr<void> SetSkewY(float angle) noexcept
    {
      return SetFunction([&] { _value.SetSkewY(angle); });
    }

    KRYS_NODISCARD DOMString ValueAsString() const noexcept override
    {
      return _value.ToString();
    }

    void Attach(svg::PropertyOwner *owner, svg::PropertyAccess access) noexcept override
    {
      Base::Attach(owner, access);
      // The matrix object is as read only as the transform.
      _value.Matrix().Reattach(this, access);
    }

    void Detach() noexcept override
    {
      Base::Detach();
      _value.Matrix().Reattach(this, Access());
    }

  private:
    SVGTransform(svg::TransformType type, const AffineTransform &matrix = {}, float angle = 0,
                 PointF rotationCenter = {}) noexcept
        : Base(svg::Transform(type, SVGMatrix::Create(this, svg::PropertyAccess::ReadWrite, matrix), angle,
                              rotationCenter))
    {
    }

    explicit SVGTransform(svg::Transform &&value) noexcept : Base(krys::move(value))
    {
      _value.Matrix().Attach(this, svg::PropertyAccess::ReadWrite);
    }

    /// @brief The steps the `set*` methods share around setting the value with @p set.
    template <typename F>
    ExceptionOr<void> SetFunction(F &&set) noexcept
    {
      // 1. If the SVGTransform object is read only, then throw a NoModificationAllowedError.
      if (IsReadOnly())
      {
        return Exception {ExceptionCode::NoModificationAllowedError};
      }
      // 2. Set the SVGTransform object's value to a new transform function value, depending on which method
      //    was called.
      // 3. Set the components of the SVGTransform object's matrix object to match the new transform function
      //    value.
      std::forward<F>(set)();
      // 4. If the SVGTransform object reflects an element of a presentation attribute value, then reserialize
      //    the reflected attribute.
      CommitChange();
      return {};
    }

    KRYS_NODISCARD svg::PropertyOwner *Owner() const noexcept override
    {
      return _owner;
    }

    /// @brief After a change to the matrix object: the transform becomes the `matrix()` it holds.
    void CommitPropertyChange(KRYS_MAYBE_UNUSED svg::Property *property) noexcept override
    {
      krys_assert(property == &_value.Matrix());
      // If the DOMMatrix would return true from its is2d method, then set the SVGTransform object's value to
      // a matrix(…) value that represents the same matrix as the DOMMatrix.
      _value.MatrixDidChange();
      // If the SVGTransform object reflects an element of a presentation attribute value, then reserialize
      // the reflected attribute.
      if (Owner())
      {
        Owner()->CommitPropertyChange(this);
      }
    }
  };
}
