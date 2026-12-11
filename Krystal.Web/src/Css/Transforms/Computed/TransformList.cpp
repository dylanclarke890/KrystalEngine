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

#include "Krystal.Web/Css/Transforms/Computed/TransformList.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"

#include "Krystal.Maths/Geometry/TransformationMatrix.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationClient.hpp"
#include "Krystal.Web/Css/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Rendering/RenderBox.hpp"

namespace krys::web::css::computed
{
  void computed::TransformList::Apply(TransformationMatrix &matrix, const SizeF &size, ZoomFactor zoom,
                                      size_t start) const noexcept
  {
    for (size_t i = start; i < _value.size(); ++i)
    {
      _value[i].Apply(matrix, size, zoom);
    }
  }

  bool computed::TransformList::Has3DOperation() const noexcept
  {
    return std::ranges::any_of(*this, [](auto &function) { return function.Is3DOperation(); });
  }

  bool computed::TransformList::IsRepresentableIn2D() const noexcept
  {
    return std::ranges::all_of(*this, [](auto &function) { return function.IsRepresentableIn2D(); });
  }

  bool computed::TransformList::AffectedByTransformOrigin() const noexcept
  {
    return std::ranges::any_of(*this, [](auto &function) { return function.IsAffectedByTransformOrigin(); });
  }

  bool computed::TransformList::IsInvertible(const LayoutSize &size) const noexcept
  {
    // The zoom doesn't change whether the transform is invertible.
    TransformationMatrix transform;
    Apply(transform, size, ZoomFactor {1.0f, 1.0f});
    return transform.IsInvertible();
  }

  bool computed::TransformList::ContainsNonInvertibleMatrix(const LayoutSize &boxSize) const noexcept
  {
    return (HasTransformOfType<computed::TransformFunctionType::Matrix>()
            || HasTransformOfType<computed::TransformFunctionType::Matrix3D>())
           && !IsInvertible(boxSize);
  }

  computed::TransformFunctionSizeDependencies
    computed::TransformList::ComputeSizeDependencies() const noexcept
  {
    computed::TransformFunctionSizeDependencies result {};
    for (auto &function : _value)
    {
      auto [isWidthDependent, isHeightDependent] = function.ComputeSizeDependencies();
      if (isWidthDependent)
      {
        result.IsWidthDependent = true;
      }
      if (isHeightDependent)
      {
        result.IsHeightDependent = true;
      }
    }
    return result;
  }
}

namespace krys::web::css
{
  KRYS_NODISCARD static bool ShouldFallBackToDiscreteInterpolation(const computed::TransformList &from,
                                                                   const computed::TransformList &to,
                                                                   const LayoutSize &boxSize) noexcept
  {
    return from.ContainsNonInvertibleMatrix(boxSize) || to.ContainsNonInvertibleMatrix(boxSize);
  }
}

namespace krys::web::css::traits
{
  bool Blend<computed::TransformList>::CanBlend(const computed::TransformList &from,
                                                const computed::TransformList &to,
                                                const BlendingContext &context) noexcept
  {
    if (context.CompositeOperation == CompositeOperation::Replace)
    {
      return !ShouldFallBackToDiscreteInterpolation(from, to, {});
    }
    return true;
  }

  computed::TransformList Blend<computed::TransformList>::operator()(const computed::TransformList &from,
                                                                     const computed::TransformList &to,
                                                                     const lerp::Context &context) noexcept
  {
    auto *renderBox = context.Client ? DynamicDowncast<RenderBox>(context.Client->Renderer()) : nullptr;
    auto boxSize = renderBox ? renderBox->BorderBoxRect().Size() : LayoutSize();

    // The precomputed prefix can't be used when accumulating, as the values accumulated may differ from those
    // of the keyframes, nor for properties other than `transform`, as it's only computed for that one.
    Maybe<uint32> prefixLengthFromContext;
    if (context.Client && context.CompositeOperation != CompositeOperation::Accumulate
        && context.Property == AnimatableCSSProperty(PropertyId::Transform))
    {
      prefixLengthFromContext = context.Client->TransformFunctionListPrefix();
    }

    return BlendTransformLists(from, to, context, boxSize, prefixLengthFromContext);
  }

  computed::TransformList Blend<computed::TransformList>::BlendTransformLists(
    const computed::TransformList &from, const computed::TransformList &to, const BlendingContext &context,
    LayoutSize boxSize, Maybe<uint32> prefixLengthFromContext) noexcept
  {
    auto fromLength = static_cast<uint32>(from.size());
    auto toLength = static_cast<uint32>(to.size());
    auto maxLength = std::max(fromLength, toLength);

    if (context.CompositeOperation == CompositeOperation::Add)
    {
      krys_debug_assert(context.Progress == 1.0);

      return computed::TransformList::Container(std::from_range, std::views::iota(0uz, fromLength + toLength)
                                                                   | std::views::transform(
                                                                     [&](auto index)
                                                                     {
                                                                       if (index < fromLength)
                                                                       {
                                                                         return from[index];
                                                                       }
                                                                       return to[index - fromLength];
                                                                     }));
    }

    bool shouldFallBackToDiscrete = ShouldFallBackToDiscreteInterpolation(from, to, boxSize);

    auto createBlendedMatrixFunctionFromOperationsSuffix = [&](size_t i) -> computed::TransformFunction
    {
      TransformationMatrix fromTransform;
      from.Apply(fromTransform, boxSize, ZoomFactor {1.0f, 1.0f}, i);

      TransformationMatrix toTransform;
      to.Apply(toTransform, boxSize, ZoomFactor {1.0f, 1.0f}, i);

      auto progress = context.Progress;
      auto compositeOperation = context.CompositeOperation;
      if (shouldFallBackToDiscrete)
      {
        progress = progress < 0.5 ? 0 : 1;
        compositeOperation = CompositeOperation::Replace;
      }

      toTransform.Blend(fromTransform, progress, compositeOperation);
      return computed::TransformFunction(computed::Matrix3DFunction(toTransform));
    };

    auto createBlendedFunction = [&](size_t i) -> computed::TransformFunction
    {
      const computed::TransformFunction *fromFunction = (i < fromLength) ? &from._value[i] : nullptr;
      const computed::TransformFunction *toFunction = (i < toLength) ? &to._value[i] : nullptr;

      if (fromFunction && toFunction)
      {
        return css::BlendTransformFunctions(fromFunction, *toFunction, context);
      }
      if (!fromFunction)
      {
        // From the identity is to the identity, backwards.
        return css::BlendTransformFunctionToIdentity(*toFunction, BlendingContext {1 - context.Progress});
      }
      return css::BlendTransformFunctionToIdentity(*fromFunction, context);
    };

    if (shouldFallBackToDiscrete)
    {
      return computed::TransformList {createBlendedMatrixFunctionFromOperationsSuffix(0)};
    }

    auto prefixLength = [&]() -> Maybe<uint32>
    {
      // If either of the transform list is empty, then we should not attempt to do a matrix blend.
      if (!fromLength || !toLength)
      {
        return {};
      }

      for (uint32 i = 0; i < maxLength; i++)
      {
        if (prefixLengthFromContext && i >= *prefixLengthFromContext)
        {
          return i;
        }

        const computed::TransformFunction *fromFunction = (i < fromLength) ? &from._value[i] : nullptr;
        const computed::TransformFunction *toFunction = (i < toLength) ? &to._value[i] : nullptr;
        if (fromFunction && toFunction && fromFunction->GetType() != toFunction->GetType()
            && !SharedPrimitiveType(fromFunction->PrimitiveType(), toFunction->PrimitiveType()))
        {
          return i;
        }
      }

      return {};
    }();

    if (prefixLength)
    {
      return computed::TransformList::Container(
        std::from_range, std::views::iota(0uz, *prefixLength + 1)
                           | std::views::transform(
                             [&](auto i)
                             {
                               if (i == *prefixLength)
                               {
                                 return createBlendedMatrixFunctionFromOperationsSuffix(i);
                               }
                               return createBlendedFunction(i);
                             }));
    }

    return computed::TransformList::Container(
      std::from_range, std::views::iota(0uz, maxLength)
                         | std::views::transform([&](auto i) { return createBlendedFunction(i); }));
  }
}
