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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/CSS/Values/Traits/Internals/VariantLike.hpp"

namespace krys::web::css::specified
{
  struct ImageOrNone;
}

namespace krys::web::css::computed
{
  /// @see https://drafts.csswg.org/css-backgrounds/#propdef-border-image-source
  struct BorderImageSource
  {
    BorderImageSource(keywords::None) noexcept
    {
    }

    BorderImageSource(computed::ImageWrapper &&image) noexcept : _image {krys::move(image.Value)}
    {
    }

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return !_image;
    }

    KRYS_NODISCARD bool IsImage() const noexcept
    {
      return !!_image;
    }

    KRYS_NODISCARD Maybe<computed::ImageWrapper> TryImage() const noexcept
    {
      return _image ? Maybe<computed::ImageWrapper> {computed::ImageWrapper {ShareRef(*_image)}} : null;
    }

    KRYS_NODISCARD RefPtr<StyleImage> TryStyleImage() const noexcept
    {
      return _image;
    }

    template <typename... F>
    decltype(auto) SwitchOn(F &&...f) const noexcept
    {
      auto visitor = krys::CreateVisitor(std::forward<F>(f)...);

      if (IsNone())
      {
        return visitor(keywords::None {});
      }
      return visitor(computed::ImageWrapper {ShareRef(*_image)});
    }

    bool operator==(const BorderImageSource &other) const noexcept
    {
      return ArePointingToEqualData(_image, other._image);
    }

  private:
    RefPtr<StyleImage> _image;
  };

  KRYS_NODISCARD inline BorderImageSource InitialBorderImageSource() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::BorderImageSource>
  {
    KRYS_NODISCARD computed::BorderImageSource operator()(const specified::ImageOrNone &,
                                                          const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::BorderImageSource>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::BorderImageSource &,
                                        const computed::BorderImageSource &) noexcept;

    KRYS_NODISCARD computed::BorderImageSource operator()(const computed::BorderImageSource &,
                                                          const computed::BorderImageSource &,
                                                          const lerp::Context &) noexcept;
  };

  template <>
  struct Shape<computed::BorderImageSource> : VariantShape
  {
  };
}
