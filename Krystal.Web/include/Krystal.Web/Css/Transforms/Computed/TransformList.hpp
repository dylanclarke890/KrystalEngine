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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Containers/FixedList.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/GeometryForward.hpp"
#include "Krystal.Web/Css/Transforms/Computed/TransformFunction.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Modifiers/SerialiseSeparated.hpp"
#include "Krystal.Web/Css/Values/Traits/Blend.hpp"
#include "Krystal.Web/Css/Values/Traits/Serialise.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutGeometryForward.hpp"

namespace krys::web::css::lerp
{
  struct Context;
}

namespace krys::web
{
  struct BlendingContext;
}

namespace krys
{
  class TransformationMatrix;
}

namespace krys::web::css::computed
{
  struct Transform;

  // <transform-list> = <transform-function>+
  // https://drafts.csswg.org/css-transforms-1/#typedef-transform-list
  struct TransformList
  {
    using Container = css::SpaceSeparated<FixedList<TransformFunction>>;
    using const_iterator = typename Container::const_iterator;
    using const_reverse_iterator = typename Container::const_reverse_iterator;
    using value_type = typename Container::value_type;

    TransformList() noexcept = default;

    TransformList(Container &&value) noexcept : _value {krys::move(value)}
    {
    }

    TransformList(TransformFunction &&transformFunction) noexcept : _value {krys::move(transformFunction)}
    {
    }

    const_iterator begin() const KRYS_LIFETIME_BOUND
    {
      return _value.begin();
    }

    const_iterator end() const KRYS_LIFETIME_BOUND
    {
      return _value.end();
    }

    const_reverse_iterator rbegin() const KRYS_LIFETIME_BOUND
    {
      return _value.rbegin();
    }

    const_reverse_iterator rend() const KRYS_LIFETIME_BOUND
    {
      return _value.rend();
    }

    KRYS_NODISCARD bool empty() const noexcept
    {
      return _value.empty();
    }

    KRYS_NODISCARD size_t size() const noexcept
    {
      return _value.size();
    }

    const TransformFunction &operator[](size_t i) const KRYS_LIFETIME_BOUND
    {
      return _value[i];
    }

    KRYS_NODISCARD bool operator==(const TransformList &) const noexcept = default;

    template <TransformFunctionType>
    KRYS_NODISCARD bool HasTransformOfType() const noexcept;

    void Apply(TransformationMatrix &, const SizeF &, size_t start = 0) const noexcept;

    // Return true if any of the operation types are 3D operation types (even if the
    // values describe affine transforms)
    KRYS_NODISCARD bool Has3DOperation() const noexcept;

    KRYS_NODISCARD bool IsRepresentableIn2D() const noexcept;

    KRYS_NODISCARD bool AffectedByTransformOrigin() const noexcept;

    KRYS_NODISCARD bool ContainsNonInvertibleMatrix(const LayoutSize &) const noexcept;

    KRYS_NODISCARD TransformFunctionSizeDependencies ComputeSizeDependencies() const noexcept;

  private:
    friend struct css::traits::Blend<TransformList>;
    friend struct Transform;

    KRYS_NODISCARD bool IsInvertible(const LayoutSize &) const noexcept;

    Container _value;
  };

  template <TransformFunctionType operationType>
  bool TransformList::HasTransformOfType() const noexcept
  {
    return std::ranges::any_of(_value, [](auto &op) { return op.GetType() == operationType; });
  }
}

namespace krys::web::css::traits
{
  template <>
  struct Serialise<computed::TransformList> : SerialiseSeparated<ValueSeparator::Space>
  {
  };

  template <>
  struct Blend<computed::TransformList>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::TransformList &, const computed::TransformList &,
                                        const BlendingContext &) noexcept;

    KRYS_NODISCARD computed::TransformList operator()(const computed::TransformList &,
                                                      const computed::TransformList &,
                                                      const css::lerp::Context &) noexcept;

  private:
    KRYS_NODISCARD static computed::TransformList
      BlendTransformLists(const computed::TransformList &, const computed::TransformList &,
                          const BlendingContext &, LayoutSize boxSize,
                          Maybe<uint32> prefixLengthFromContext) noexcept;
  };
}

KRYS_DEFINE_RANGE_LIKE_CONFORMANCE(krys::web::css::computed::TransformList)
