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

#include "Krystal.Core/Memory/PointerComparison.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Box/Computed/GeometryBox.hpp"
#include "Krystal.Web/Css/Masking/Specified/Types/GeometryBox.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Rendering/PathOperation.hpp"

namespace krys::web::css::computed
{
  struct OffsetPath;
}

namespace krys::web::css::specified
{
  struct Url;
}

namespace krys::web::css::computed
{
  struct ClipPath;

  // <ray-path> = <ray()> || <coord-box>
  struct RayPath
  {
    explicit RayPath(Ref<RayPathOperation> &&operation) noexcept : _operation {krys::move(operation)}
    {
    }

    explicit RayPath(const Ref<RayPathOperation> &operation) noexcept : _operation {operation}
    {
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE const computed::RayFunction &Ray() const noexcept
    {
      return _operation->Ray();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE css::computed::GeometryBox ReferenceBox() const noexcept
    {
      return _operation->ReferenceBox();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (ReferenceBox() == css::computed::GeometryBox::BoxMissing)
      {
        return visitor(Ray());
      }
      return visitor(css::CreateSpaceSeparated(Ray(), ReferenceBox()));
    }

    KRYS_NODISCARD bool operator==(const RayPath &other) const noexcept
    {
      return ArePointingToEqualData(_operation, other._operation);
    }

  private:
    friend ClipPath;
    friend computed::OffsetPath;

    friend Maybe<web::Path> TryPath(const RayPath &, const TransformOperationData &) noexcept;

    Ref<RayPathOperation> _operation;
  };

  // <reference-path> = <url> || <coord-box>
  struct ReferencePath
  {
    explicit ReferencePath(Ref<ReferencePathOperation> &&operation) noexcept
        : _operation {krys::move(operation)}
    {
    }

    explicit ReferencePath(const Ref<ReferencePathOperation> &operation) noexcept : _operation {operation}
    {
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE const computed::Url &Url() const noexcept
    {
      return _operation->Url();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE const CSSOMStringAtom &Fragment() const noexcept
    {
      return _operation->Fragment();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE css::computed::GeometryBox ReferenceBox() const noexcept
    {
      return _operation->ReferenceBox();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (ReferenceBox() == css::computed::GeometryBox::BoxMissing)
      {
        return visitor(Url());
      }
      return visitor(css::CreateSpaceSeparated(Url(), ReferenceBox()));
    }

    KRYS_NODISCARD bool operator==(const ReferencePath &other) const noexcept
    {
      return ArePointingToEqualData(_operation, other._operation);
    }

  private:
    friend ClipPath;
    friend computed::OffsetPath;

    friend Maybe<web::Path> TryPath(const ReferencePath &, const TransformOperationData &) noexcept;

    Ref<ReferencePathOperation> _operation;
  };

  // <basic-shape-path> = <basic-shape> || <coord-box>
  struct BasicShapePath
  {
    explicit BasicShapePath(Ref<ShapePathOperation> &&operation) noexcept : _operation {krys::move(operation)}
    {
    }

    explicit BasicShapePath(const Ref<ShapePathOperation> &operation) noexcept : _operation {operation}
    {
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE const computed::BasicShape &GetShape() const noexcept
    {
      return _operation->GetShape();
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE css::computed::GeometryBox ReferenceBox() const noexcept
    {
      return _operation->ReferenceBox();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (ReferenceBox() == css::computed::GeometryBox::BoxMissing)
      {
        return visitor(GetShape());
      }
      return visitor(css::CreateSpaceSeparated(GetShape(), ReferenceBox()));
    }

    KRYS_NODISCARD bool operator==(const BasicShapePath &other) const noexcept
    {
      return ArePointingToEqualData(_operation, other._operation);
    }

  private:
    friend ClipPath;
    friend computed::OffsetPath;

    friend Maybe<web::Path> TryPath(const BasicShapePath &, const TransformOperationData &) noexcept;

    Ref<ShapePathOperation> _operation;
  };

  // <box-path> = <coord-box>
  struct BoxPath
  {
    explicit BoxPath(Ref<BoxPathOperation> &&operation) noexcept : _operation {krys::move(operation)}
    {
    }

    explicit BoxPath(const Ref<BoxPathOperation> &operation) noexcept : _operation {operation}
    {
    }

    KRYS_NODISCARD KRYS_ALWAYS_INLINE css::computed::GeometryBox ReferenceBox() const noexcept
    {
      return _operation->ReferenceBox();
    }

    template <typename... F>
    KRYS_NODISCARD decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);
      return visitor(ReferenceBox());
    }

    KRYS_NODISCARD bool operator==(const BoxPath &other) const noexcept
    {
      return _operation.get() == other._operation.get();
    }

  private:
    friend ClipPath;
    friend computed::OffsetPath;

    friend Maybe<web::Path> TryPath(const BoxPath &, const TransformOperationData &) noexcept;

    Ref<BoxPathOperation> _operation;
  };

  KRYS_NODISCARD inline Maybe<web::Path> TryPath(const RayPath &rayPath,
                                                 const TransformOperationData &data) noexcept
  {
    return rayPath._operation->GetPath(data);
  }

  KRYS_NODISCARD inline Maybe<web::Path> TryPath(const ReferencePath &referencePath,
                                                 const TransformOperationData &data) noexcept
  {
    return referencePath._operation->GetPath(data);
  }

  KRYS_NODISCARD inline Maybe<web::Path> TryPath(const BasicShapePath &basicShapePath,
                                                 const TransformOperationData &data) noexcept
  {
    return basicShapePath._operation->GetPath(data);
  }

  KRYS_NODISCARD inline Maybe<web::Path> TryPath(const BoxPath &boxPath,
                                                 const TransformOperationData &data) noexcept
  {
    return boxPath._operation->GetPath(data);
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::BasicShapePath>
  {
    void operator()(StringBuilder &, const computed::BasicShapePath &,
                    computed::PathConversion = computed::PathConversion::None) noexcept;
  };
}

namespace krys::web::css
{
  /// @brief The reference box a `<geometry-box>` names.
  KRYS_NODISCARD css::computed::GeometryBox ToCSSBoxType(const specified::GeometryBox &box) noexcept;

  /// @brief The `<geometry-box>` naming @p box, or none for `css::computed::GeometryBox::BoxMissing`.
  KRYS_NODISCARD Maybe<specified::GeometryBox> ToGeometryBox(css::computed::GeometryBox box) noexcept;

  /// @brief The path of a `<url>` referencing an SVG element in the tree scope of @p state's element.
  // FIXME: References aren't hooked up to support remote URLs yet, so only document-local ones work.
  KRYS_NODISCARD Ref<PathOperation> ReferencePathOperationFor(const StyleBuilderState &state,
                                                              const specified::Url &url) noexcept;

  // `BasicShapePath` is special-cased to handle non-standard `PathConversion` argument.
}

namespace krys::web::css::traits
{
  template <>
  struct Shape<computed::RayPath> : VariantShape
  {
  };

  template <>
  struct Shape<computed::ReferencePath> : VariantShape
  {
  };

  template <>
  struct Shape<computed::BasicShapePath> : VariantShape
  {
  };

  template <>
  struct Shape<computed::BoxPath> : VariantShape
  {
  };
}
