/*
 * Copyright (C) 2022 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Painting/Effects/PathOperation.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/CSS/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthPercentageBlending.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberBlending.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Painting/Effects/MotionPath.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGPathElement.hpp"
#include "Krystal.Web/SVG/SVGPathData.hpp"

namespace krys::web
{
  // MARK: - ReferencePathOperation

  Ref<ReferencePathOperation> ReferencePathOperation::Create(const css::computed::Url &url,
                                                             const CSSOMStringAtom &fragment,
                                                             const web::SVGElement *element) noexcept
  {
    return AdoptRef(*new ReferencePathOperation(url, fragment, element));
  }

  Ref<ReferencePathOperation> ReferencePathOperation::Create(Maybe<Path> &&path) noexcept
  {
    return AdoptRef(*new ReferencePathOperation(krys::move(path)));
  }

  Ref<PathOperation> ReferencePathOperation::Clone() const noexcept
  {
    auto path = _path;
    return AdoptRef(*new ReferencePathOperation(krys::move(path)));
  }

  bool ReferencePathOperation::Equals(const PathOperation &other) const noexcept
  {
    if (!IsSameType(other))
    {
      return false;
    }
    return _url == Downcast<ReferencePathOperation>(other)._url;
  }

  ReferencePathOperation::ReferencePathOperation(css::computed::Url url, CSSOMStringAtom fragment,
                                                 const web::SVGElement *element) noexcept
      : PathOperation(Type::Reference), _url(krys::move(url)), _fragment(krys::move(fragment))
  {
    if (Is<SVGPathElement>(element) || Is<SVGGeometryElement>(element))
    {
      _path = PathFromGraphicsElement(*element);
    }
  }

  ReferencePathOperation::ReferencePathOperation(Maybe<Path> &&path) noexcept
      : PathOperation(Type::Reference), _fragment(null), _path(krys::move(path))
  {
  }

  // MARK: - ShapePathOperation

  Ref<ShapePathOperation> ShapePathOperation::Create(css::computed::BasicShape shape,
                                                     css::computed::GeometryBox referenceBox) noexcept
  {
    return AdoptRef(*new ShapePathOperation(krys::move(shape), referenceBox));
  }

  Ref<PathOperation> ShapePathOperation::Clone() const noexcept
  {
    auto shape = _shape;
    return AdoptRef(*new ShapePathOperation(krys::move(shape), _referenceBox));
  }

  bool ShapePathOperation::CanBlend(const PathOperation &to) const noexcept
  {
    const auto *toOperation = DynamicDowncast<ShapePathOperation>(to);
    return toOperation && css::CanBlend(_shape, toOperation->_shape);
  }

  RefPtr<PathOperation> ShapePathOperation::Blend(const PathOperation *to,
                                                  const BlendingContext &context) const noexcept
  {
    const auto &toShapePathOperation = Downcast<ShapePathOperation>(*to);
    return ShapePathOperation::Create(css::Blend(_shape, toShapePathOperation._shape, context));
  }

  Maybe<Path> ShapePathOperation::GetPath(const TransformOperationData &data) const noexcept
  {
    return MotionPath::ComputePathForShape(*this, data);
  }

  bool ShapePathOperation::Equals(const PathOperation &other) const noexcept
  {
    if (!IsSameType(other))
    {
      return false;
    }
    const auto &shapeOther = Downcast<ShapePathOperation>(other);
    return _shape == shapeOther._shape && _referenceBox == shapeOther._referenceBox;
  }

  // MARK: - BoxPathOperation

  Ref<BoxPathOperation> BoxPathOperation::Create(css::computed::GeometryBox referenceBox) noexcept
  {
    return AdoptRef(*new BoxPathOperation(referenceBox));
  }

  Ref<PathOperation> BoxPathOperation::Clone() const noexcept
  {
    return AdoptRef(*new BoxPathOperation(ReferenceBox()));
  }

  Maybe<Path> BoxPathOperation::GetPath(const TransformOperationData &data) const noexcept
  {
    return MotionPath::ComputePathForBox(*this, data);
  }

  // MARK: - RayPathOperation

  Ref<RayPathOperation> RayPathOperation::Create(css::computed::RayFunction &&ray,
                                                 css::computed::GeometryBox referenceBox) noexcept
  {
    return AdoptRef(*new RayPathOperation(krys::move(ray), referenceBox));
  }

  Ref<RayPathOperation> RayPathOperation::Create(const css::computed::RayFunction &ray,
                                                 css::computed::GeometryBox referenceBox) noexcept
  {
    return AdoptRef(*new RayPathOperation(ray, referenceBox));
  }

  Ref<PathOperation> RayPathOperation::Clone() const noexcept
  {
    return AdoptRef(*new RayPathOperation(_ray, _referenceBox));
  }

  bool RayPathOperation::CanBlend(const PathOperation &to) const noexcept
  {
    const auto *toRayPathOperation = DynamicDowncast<RayPathOperation>(to);
    return toRayPathOperation && css::CanBlend(_ray, toRayPathOperation->_ray)
           && _referenceBox == toRayPathOperation->ReferenceBox();
  }

  RefPtr<PathOperation> RayPathOperation::Blend(const PathOperation *to,
                                                const BlendingContext &context) const noexcept
  {
    const auto &toRayPathOperation = Downcast<RayPathOperation>(*to);
    return RayPathOperation::Create(css::Blend(_ray, toRayPathOperation._ray, context), _referenceBox);
  }

  Maybe<Path> RayPathOperation::GetPath(const TransformOperationData &data) const noexcept
  {
    return MotionPath::ComputePathForRay(*this, data);
  }

  bool RayPathOperation::Equals(const PathOperation &other) const noexcept
  {
    if (!IsSameType(other))
    {
      return false;
    }
    return _ray == Downcast<RayPathOperation>(other)._ray;
  }
}
