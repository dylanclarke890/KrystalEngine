/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY,
 * OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR
 * TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF
 * THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Masking/Computed/PathOperationWrappers.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/Conversions.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Css/Values/Traits/ToPlatform.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web
{
  struct BlendingContext;
  class RenderStyle;
}

namespace krys::web::css
{
  class StyleBuilderState;
}

namespace krys::web::css::specified
{
  struct OffsetPath;
}

namespace krys::web::css::computed
{
  // <'offset-path'> = none | [ [ <ray()> | <url> | <basic-shape> ] || <coord-box> ]
  // https://drafts.csswg.org/motion-1/#propdef-offset-path
  struct OffsetPath
  {
    OffsetPath(css::keywords::None) noexcept : _operation {nullptr}
    {
    }

    OffsetPath(css::computed::RayPath &&ray) noexcept : _operation {krys::move(ray._operation)}
    {
    }

    OffsetPath(const css::computed::RayPath &ray) noexcept : _operation {ray._operation}
    {
    }

    OffsetPath(css::computed::ReferencePath &&reference) noexcept
        : _operation {krys::move(reference._operation)}
    {
    }

    OffsetPath(const css::computed::ReferencePath &reference) noexcept : _operation {reference._operation}
    {
    }

    OffsetPath(css::computed::BasicShapePath &&basicShape) noexcept
        : _operation {krys::move(basicShape._operation)}
    {
    }

    OffsetPath(const css::computed::BasicShapePath &basicShape) noexcept : _operation {basicShape._operation}
    {
    }

    OffsetPath(css::computed::BoxPath &&box) noexcept : _operation {krys::move(box._operation)}
    {
    }

    OffsetPath(const css::computed::BoxPath &box) noexcept : _operation {box._operation}
    {
    }

    explicit OffsetPath(RefPtr<PathOperation> &&operation) noexcept : _operation {krys::move(operation)}
    {
    }

    explicit OffsetPath(const RefPtr<PathOperation> &operation) noexcept : _operation {operation}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return !_operation;
    }

    KRYS_NODISCARD bool IsRay() const noexcept
    {
      return _operation && Is<RayPathOperation>(*_operation);
    }

    KRYS_NODISCARD bool IsReference() const noexcept
    {
      return _operation && Is<ReferencePathOperation>(*_operation);
    }

    KRYS_NODISCARD bool IsBasicShape() const noexcept
    {
      return _operation && Is<ShapePathOperation>(*_operation);
    }

    KRYS_NODISCARD bool IsBox() const noexcept
    {
      return _operation && Is<BoxPathOperation>(*_operation);
    }

    KRYS_NODISCARD Maybe<css::computed::RayPath> TryRay() const noexcept;

    KRYS_NODISCARD Maybe<css::computed::ReferencePath> TryReference() const noexcept;

    KRYS_NODISCARD Maybe<css::computed::BasicShapePath> TryBasicShape() const noexcept;

    KRYS_NODISCARD Maybe<css::computed::BoxPath> TryBox() const noexcept;

    KRYS_NODISCARD bool AffectedByTransformOrigin() const noexcept
    {
      return !IsNone();
    }

    template <typename>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept;

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...) const noexcept;

    KRYS_NODISCARD bool operator==(const OffsetPath &other) const noexcept
    {
      return ArePointingToEqualData(_operation, other._operation);
    }

  private:
    friend struct css::traits::Blend<OffsetPath>;
    friend struct css::ToPlatform<OffsetPath>;

    friend Maybe<web::Path> TryPath(const OffsetPath &, const TransformOperationData &) noexcept;

    RefPtr<PathOperation> _operation;
  };

  KRYS_NODISCARD inline Maybe<web::Path> TryPath(const OffsetPath &offsetPath,
                                                 const TransformOperationData &data) noexcept
  {
    const auto &operation = offsetPath._operation;
    if (!operation)
    {
      return {};
    }
    return operation->GetPath(data);
  }

  template <typename T>
  bool OffsetPath::HoldsAlternative() const noexcept
  {
    if constexpr (std::same_as<T, css::keywords::None>)
    {
      return IsNone();
    }
    else if constexpr (std::same_as<T, css::computed::RayPath>)
    {
      return IsRay();
    }
    else if constexpr (std::same_as<T, css::computed::ReferencePath>)
    {
      return IsReference();
    }
    else if constexpr (std::same_as<T, css::computed::BasicShapePath>)
    {
      return IsBasicShape();
    }
    else if constexpr (std::same_as<T, css::computed::BoxPath>)
    {
      return IsBox();
    }
  }

  template <typename... F>
  decltype(auto) OffsetPath::SwitchOn(F &&...f) const noexcept
  {
    auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

    if (!_operation)
    {
      return visitor(css::keywords::None {});
    }

    switch (_operation->GetType())
    {
      case PathOperation::Type::Reference:
        return visitor(css::computed::ReferencePath {Downcast<ReferencePathOperation>(_operation)});
      case PathOperation::Type::Shape:
        return visitor(css::computed::BasicShapePath {Downcast<ShapePathOperation>(_operation)});
      case PathOperation::Type::Box:
        return visitor(css::computed::BoxPath {Downcast<BoxPathOperation>(_operation)});
      case PathOperation::Type::Ray:
        return visitor(css::computed::RayPath {Downcast<RayPathOperation>(_operation)});
    }
    krys_unreachable();
  }

  inline Maybe<css::computed::RayPath> OffsetPath::TryRay() const noexcept
  {
    if (auto *ray = DynamicDowncast<RayPathOperation>(_operation.get()))
    {
      return css::computed::RayPath {ShareRef(*ray)};
    }
    return {};
  }

  inline Maybe<css::computed::ReferencePath> OffsetPath::TryReference() const noexcept
  {
    if (auto *reference = DynamicDowncast<ReferencePathOperation>(_operation.get()))
    {
      return css::computed::ReferencePath {ShareRef(*reference)};
    }
    return {};
  }

  inline Maybe<css::computed::BasicShapePath> OffsetPath::TryBasicShape() const noexcept
  {
    if (auto *basicShape = DynamicDowncast<ShapePathOperation>(_operation.get()))
    {
      return css::computed::BasicShapePath {ShareRef(*basicShape)};
    }
    return {};
  }

  inline Maybe<css::computed::BoxPath> OffsetPath::TryBox() const noexcept
  {
    if (auto *box = DynamicDowncast<BoxPathOperation>(_operation.get()))
    {
      return css::computed::BoxPath {ShareRef(*box)};
    }
    return {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::OffsetPath>
  {
    KRYS_NODISCARD computed::OffsetPath operator()(const specified::OffsetPath &,
                                                   const css::StyleBuilderState &) noexcept;
  };

  template <>
  struct Serialise<computed::OffsetPath>
  {
    void operator()(StringBuilder &, const computed::OffsetPath &, const RenderStyle &) noexcept;
  };

  template <>
  struct Blend<computed::OffsetPath>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::OffsetPath &, const computed::OffsetPath &) noexcept;

    KRYS_NODISCARD computed::OffsetPath operator()(const computed::OffsetPath &, const computed::OffsetPath &,
                                                   const BlendingContext &) noexcept;
  };
}

namespace krys::web::css
{
  template <>
  struct ToPlatform<css::computed::OffsetPath>
  {
    KRYS_NODISCARD RefPtr<PathOperation> operator()(const css::computed::OffsetPath &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::OffsetPath)
