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

#include "Krystal.Web/Css/Modules/Masking/Computed/PathOperationWrappers.hpp"
#include "Krystal.Web/Style/Values/Types.hpp"

namespace krys::web::style
{
  struct OffsetPath;
}

namespace krys::web::css::computed
{
  struct ClipPath;

  // <'clip-path'> = none | <url> | [ <basic-shape> || <geometry-box> ]
  struct ClipPath
  {
    ClipPath(css::keywords::None) noexcept : _operation {nullptr}
    {
    }

    ClipPath(css::computed::ReferencePath &&reference) noexcept
        : _operation {krys::move(reference._operation)}
    {
    }

    ClipPath(const css::computed::ReferencePath &reference) noexcept : _operation {reference._operation}
    {
    }

    ClipPath(css::computed::BasicShapePath &&basicShape) noexcept
        : _operation {krys::move(basicShape._operation)}
    {
    }

    ClipPath(const css::computed::BasicShapePath &basicShape) noexcept : _operation {basicShape._operation}
    {
    }

    ClipPath(css::computed::BoxPath &&box) noexcept : _operation {krys::move(box._operation)}
    {
    }

    ClipPath(const css::computed::BoxPath &box) noexcept : _operation {box._operation}
    {
    }

    explicit ClipPath(RefPtr<PathOperation> &&operation) noexcept : _operation {krys::move(operation)}
    {
      krys_assert(IsValid(_operation));
    }

    explicit ClipPath(const RefPtr<PathOperation> &operation) noexcept : _operation {operation}
    {
      krys_assert(IsValid(_operation));
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return !_operation;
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

    KRYS_NODISCARD Maybe<css::computed::ReferencePath> TryReference() const noexcept;

    KRYS_NODISCARD Maybe<css::computed::BasicShapePath> TryBasicShape() const noexcept;

    KRYS_NODISCARD Maybe<css::computed::BoxPath> TryBox() const noexcept;

    template <typename>
    KRYS_NODISCARD bool HoldsAlternative() const noexcept;

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...) const noexcept;

    KRYS_NODISCARD bool operator==(const ClipPath &other) const noexcept
    {
      return ArePointingToEqualData(_operation, other._operation);
    }

  private:
    friend struct style::Blending<ClipPath>;

    friend CSSBoxType ReferenceBox(const ClipPath &) noexcept;

    friend Maybe<web::Path> TryPath(const ClipPath &, const TransformOperationData &) noexcept;

    KRYS_NODISCARD static bool IsValid(const RefPtr<PathOperation> &operation) noexcept
    {
      return !operation || !Is<RayPathOperation>(*operation);
    }

    RefPtr<PathOperation> _operation;
  };

  KRYS_NODISCARD inline Maybe<web::Path> TryPath(const ClipPath &clipPath,
                                                 const TransformOperationData &data) noexcept
  {
    const auto &operation = clipPath._operation;
    if (!operation)
    {
      return {};
    }
    return operation->GetPath(data);
  }

  template <typename T>
  bool ClipPath::HoldsAlternative() const noexcept
  {
    if constexpr (std::same_as<T, css::keywords::None>)
    {
      return IsNone();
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
  decltype(auto) ClipPath::SwitchOn(F &&...f) const noexcept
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
      case PathOperation::Type::Ray: break;
    }
    krys_unreachable();
  }

  inline Maybe<css::computed::ReferencePath> ClipPath::TryReference() const noexcept
  {
    if (auto *reference = DynamicDowncast<ReferencePathOperation>(_operation.get()))
    {
      return css::computed::ReferencePath {ShareRef(*reference)};
    }
    return {};
  }

  inline Maybe<css::computed::BasicShapePath> ClipPath::TryBasicShape() const noexcept
  {
    if (auto *basicShape = DynamicDowncast<ShapePathOperation>(_operation.get()))
    {
      return css::computed::BasicShapePath {ShareRef(*basicShape)};
    }
    return {};
  }

  inline Maybe<css::computed::BoxPath> ClipPath::TryBox() const noexcept
  {
    if (auto *box = DynamicDowncast<BoxPathOperation>(_operation.get()))
    {
      return css::computed::BoxPath {ShareRef(*box)};
    }
    return {};
  }
}

namespace krys::web::style
{
  // MARK: - Conversion

  template <>
  struct CSSValueConversion<css::computed::ClipPath>
  {
    KRYS_NODISCARD css::computed::ClipPath operator()(BuilderState &, const css::Value &) noexcept;
  };

  /// @brief The specified value a computed `clip-path` serialises as, held as a typed value.
  template <>
  struct CSSValueCreation<css::computed::ClipPath>
  {
    KRYS_NODISCARD Ref<css::Value> operator()(css::ValuePool &, const RenderStyle &,
                                              const css::computed::ClipPath &) noexcept;
  };

  // MARK: - Blending

  template <>
  struct Blending<css::computed::ClipPath>
  {
    KRYS_NODISCARD static bool CanBlend(const css::computed::ClipPath &,
                                        const css::computed::ClipPath &) noexcept;

    KRYS_NODISCARD css::computed::ClipPath Blend(const css::computed::ClipPath &,
                                                 const css::computed::ClipPath &,
                                                 const BlendingContext &) noexcept;
  };
}

KRYS_DEFINE_VARIANT_LIKE_CONFORMANCE(krys::web::css::computed::ClipPath)
