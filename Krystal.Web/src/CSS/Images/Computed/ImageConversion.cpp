#include "Krystal.Web/CSS/Cascade/Builder/StyleBuilderState.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Images/Computed/Gradient.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageWrapper.hpp"
#include "Krystal.Web/CSS/Images/Specified/Image.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/NumberConversion.hpp"
#include "Krystal.Web/CSS/Values/Computed/Url.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/Loader/Cache/CachedResourceLoader.hpp"
#include "Krystal.Web/Loader/Cache/MemoryCache.hpp"
#include "Krystal.Web/Rendering/Style/StyleCachedImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleCrossfadeImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleFilterImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleGradientImage.hpp"
#include "Krystal.Web/Rendering/Style/StyleImageSet.hpp"
#include "Krystal.Web/Rendering/Style/StyleInvalidImage.hpp"
#include <algorithm>
#include <numeric>

namespace krys::web::css
{
  namespace
  {
    KRYS_NODISCARD Ref<StyleImage> MakeImage(const specified::Image &, const StyleBuilderState &) noexcept;

    KRYS_NODISCARD Ref<StyleImage> MakeImage(const specified::ImageUrl &url,
                                             const StyleBuilderState &state) noexcept
    {
      if (url.IsInvalid())
      {
        return StyleInvalidImage::Create();
      }

      // What the document has already loaded is used straight away rather than requested again.
      auto location = ToComputed<computed::Url>(url.Location, state);
      auto key = MemoryCache::RemoveFragmentIdentifierIfNeeded(location.Resolved);
      auto *loaded =
        DynamicDowncast<CachedImage>(state.GetDocument().GetCachedResourceLoader().GetCachedResource(key));
      return StyleCachedImage::Create(krys::move(location), url.InitiatorType,
                                      CachedResourceHandle<CachedImage> {loaded});
    }

    KRYS_NODISCARD Ref<StyleImage> MakeImage(const specified::Gradient &gradient,
                                             const StyleBuilderState &state) noexcept
    {
      const VariantBase<specified::Gradient> &functions = gradient;
      return StyleGradientImage::Create(ToComputed<computed::Gradient>(functions, state));
    }

    KRYS_NODISCARD Ref<StyleImage> MakeImage(const specified::ImageSetFunction &imageSet,
                                             const StyleBuilderState &state) noexcept
    {
      List<ImageCandidate> candidates;
      candidates.reserve(imageSet->Options.size());
      for (const auto &option : imageSet->Options)
      {
        auto resolution = static_cast<float>(ToComputed(option.Density, state).Value);
        auto type = option.Type ? Maybe<CSSOMString> {option.Type->Parameters} : null;
        candidates.push_back({MakeImage(option.Source, state), resolution, krys::move(type)});
      }

      // The candidates stay in the order they were written, for serialisation. These are their indices from
      // the lowest resolution to the highest.
      List<size_t> byResolution(candidates.size());
      std::iota(byResolution.begin(), byResolution.end(), 0uz);
      std::ranges::stable_sort(byResolution, {}, [&](size_t i) { return candidates[i].ScaleFactor; });
      return StyleImageSet::Create(krys::move(candidates), krys::move(byResolution));
    }

    /// @see https://drafts.csswg.org/css-images-4/#cross-fade-function
    KRYS_NODISCARD Ref<StyleImage> MakeImage(const specified::CrossFadeFunction &crossFade,
                                             const StyleBuilderState &state) noexcept
    {
      auto sourceOf = [&](const specified::CrossFadeImage &image) -> Ref<StyleImage>
      {
        // FIXME: Colours, as solid colour images.
        const auto *source = std::get_if<specified::Image>(&image.Source);
        return source ? MakeImage(*source, state) : Ref<StyleImage> {StyleInvalidImage::Create()};
      };

      const auto &images = crossFade->Images;
      if (images.size() == 1uz)
      {
        // FIXME: A weight below 100% fades the image towards transparent.
        return sourceOf(images[0uz]);
      }
      if (images.size() != 2uz)
      {
        // FIXME: Blending more than two images.
        return StyleInvalidImage::Create();
      }

      // Images without a weight share what's left of 100%.
      double given = 0;
      size_t missing = 0;
      for (const auto &image : images)
      {
        if (image.Weight)
        {
          given += ToComputed(*image.Weight, state).Value;
        }
        else
        {
          ++missing;
        }
      }
      double share = missing ? std::max(0.0, 100.0 - given) / static_cast<double>(missing) : 0.0;

      // FIXME: Weights that add up to less than 100% leave the rest transparent. They're scaled up instead.
      double total = given + share * static_cast<double>(missing);
      double second = images[1uz].Weight ? ToComputed(*images[1uz].Weight, state).Value : share;
      return StyleCrossfadeImage::Create(sourceOf(images[0uz]), sourceOf(images[1uz]),
                                         total > 0 ? second / total : 0.5);
    }

    KRYS_NODISCARD Ref<StyleImage> MakeImage(const specified::FilterImageFunction &filter,
                                             const StyleBuilderState &state) noexcept
    {
      return StyleFilterImage::Create(MakeImage(filter->Source, state),
                                      ToComputed<computed::Filter>(filter->Effects, state));
    }

    Ref<StyleImage> MakeImage(const specified::Image &image, const StyleBuilderState &state) noexcept
    {
      return krys::SwitchOn(image, [&](const auto &kind) { return MakeImage(*kind, state); });
    }
  }

  computed::ImageWrapper
    traits::ToComputed<computed::ImageWrapper>::operator()(const specified::Image &image,
                                                           const StyleBuilderState &state) noexcept
  {
    return {MakeImage(image, state)};
  }
}
