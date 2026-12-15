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

#include "Krystal.Web/CSS/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/CSS/CSSOM/Property.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/Values/Interpolation/InterpolationContext.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Graphics/Blending/BlendingContext.hpp"
#include "Krystal.Web/Rendering/Style/StyleCachedImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleCrossfadeImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleFilterImage.hpp"

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD computed::ImageWrapper CrossfadeBlend(Ref<StyleCachedImage> &&fromStyleImage,
                                                         Ref<StyleCachedImage> &&toStyleImage,
                                                         const BlendingContext &context) noexcept
    {
      // If progress is at one of the extremes, we want getComputedStyle to show the image,
      // not a completed cross-fade, so we hand back one of the existing images.
      if (!context.Progress)
      {
        return computed::ImageWrapper {krys::move(fromStyleImage)};
      }
      if (context.Progress == 1)
      {
        return computed::ImageWrapper {krys::move(toStyleImage)};
      }
      if (!fromStyleImage->GetCachedImage() || !toStyleImage->GetCachedImage())
      {
        return computed::ImageWrapper {krys::move(toStyleImage)};
      }
      return computed::ImageWrapper {
        StyleCrossfadeImage::Create(krys::move(fromStyleImage), krys::move(toStyleImage), context.Progress)};
    }

    KRYS_NODISCARD computed::ImageWrapper FilterBlend(RefPtr<StyleImage> inputImage,
                                                      const computed::Filter &from,
                                                      const computed::Filter &to,
                                                      const lerp::Context &context) noexcept
    {
      return computed::ImageWrapper {
        StyleFilterImage::Create(krys::move(inputImage), Blend(from, to, context))};
    }
  }
}

namespace krys::web::css::traits
{
  void Serialise<computed::ImageWrapper>::operator()(StringBuilder &builder,
                                                     const computed::ImageWrapper &value,
                                                     const ComputedStyle &style) noexcept
  {
    css::Serialise(builder, value.Value->ToSpecified(style));
  }

  computed::ImageWrapper Blend<computed::ImageWrapper>::operator()(const computed::ImageWrapper &a,
                                                                   const computed::ImageWrapper &b,
                                                                   const lerp::Context &context) noexcept
  {
    if (!context.Progress)
    {
      return a;
    }

    if (context.Progress == 1.0)
    {
      return b;
    }

    RefPtr<StyleImage> aSelectedUnchecked = ShareRefPtr(a.Value->SelectedImage());
    RefPtr<StyleImage> bSelectedUnchecked = ShareRefPtr(b.Value->SelectedImage());
    if (!aSelectedUnchecked || !bSelectedUnchecked)
    {
      if (aSelectedUnchecked)
      {
        return computed::ImageWrapper {Ref<StyleImage> {krys::move(aSelectedUnchecked)}};
      }
      if (bSelectedUnchecked)
      {
        return computed::ImageWrapper {Ref<StyleImage> {krys::move(bSelectedUnchecked)}};
      }
      return context.Progress > 0.5 ? b : a;
    }

    Ref<StyleImage> aSelected {krys::move(aSelectedUnchecked)};
    Ref<StyleImage> bSelected {krys::move(bSelectedUnchecked)};

    // Interpolation between two generated images. Cross fade for all other cases.
    const auto *aFilter = DynamicDowncast<StyleFilterImage>(*aSelected);
    const auto *bFilter = DynamicDowncast<StyleFilterImage>(*bSelected);
    const auto *aCrossfade = DynamicDowncast<StyleCrossfadeImage>(*aSelected);
    const auto *bCrossfade = DynamicDowncast<StyleCrossfadeImage>(*bSelected);
    auto *aCachedImage = DynamicDowncast<StyleCachedImage>(*aSelected);
    auto *bCachedImage = DynamicDowncast<StyleCachedImage>(*bSelected);

    if (aFilter && bFilter)
    {
      // Interpolation of generated images is only possible if the input images are equal.
      // Otherwise fall back to cross fade animation.
      if (aFilter->EqualInputImages(*bFilter) && aFilter->InputImage()
          && Is<StyleCachedImage>(*aFilter->InputImage()))
      {
        return FilterBlend(aFilter->InputImage(), aFilter->GetFilter(), bFilter->GetFilter(), context);
      }
    }
    else if (aCrossfade && bCrossfade)
    {
      if (aCrossfade->EqualInputImages(*bCrossfade))
      {
        if (auto crossfadeBlend = bCrossfade->Blend(*aCrossfade, context))
        {
          return computed::ImageWrapper {Ref<StyleImage> {krys::move(crossfadeBlend)}};
        }
      }
    }
    else if (aFilter && bCachedImage)
    {
      auto aFilterInputImage = aFilter->InputImage();
      const auto *aFilterCachedInputImage =
        aFilterInputImage ? DynamicDowncast<StyleCachedImage>(*aFilterInputImage) : nullptr;
      if (aFilterCachedInputImage && bCachedImage->Equals(*aFilterCachedInputImage))
      {
        return FilterBlend(krys::move(aFilterInputImage), aFilter->GetFilter(),
                           computed::Filter {keywords::None {}}, context);
      }
    }
    else if (aCachedImage && bFilter)
    {
      auto bFilterInputImage = bFilter->InputImage();
      const auto *bFilterCachedInputImage =
        bFilterInputImage ? DynamicDowncast<StyleCachedImage>(*bFilterInputImage) : nullptr;
      if (bFilterCachedInputImage && aCachedImage->Equals(*bFilterCachedInputImage))
      {
        return FilterBlend(krys::move(bFilterInputImage), computed::Filter {keywords::None {}},
                           bFilter->GetFilter(), context);
      }
    }

    if (aCachedImage && bCachedImage)
    {
      return CrossfadeBlend(ShareRef(*aCachedImage), ShareRef(*bCachedImage), context);
    }

    // FIXME: Add support for interpolation between two *gradient() functions.
    // @see https://bugs.webkit.org/show_bug.cgi?id=119956
    // FIXME: Add support cross fade between cached and generated images.
    // @see https://bugs.webkit.org/show_bug.cgi?id=78293

    return computed::ImageWrapper {krys::move(bSelected)};
  }
}
