#include "Krystal.Web/Rendering/Style/StyleImageSet.hpp"
#include "Krystal.Image/ImageDecoder.hpp"
#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"

namespace krys::web
{
  Ref<StyleImageSet> StyleImageSet::Create(List<ImageCandidate> &&candidates,
                                           List<size_t> &&byResolution) noexcept
  {
    krys_debug_assert_msg(candidates.size() == byResolution.size(), "Each candidate needs one index.");
    return AdoptRef(*new StyleImageSet(krys::move(candidates), krys::move(byResolution)));
  }

  StyleImageSet::StyleImageSet(List<ImageCandidate> &&candidates, List<size_t> &&byResolution) noexcept
      : StyleSelectingImage {Kind::ImageSet}, _candidates {krys::move(candidates)},
        _byResolution {krys::move(byResolution)}
  {
  }

  StyleImageSet::~StyleImageSet() noexcept = default;

  bool StyleImageSet::Equals(const StyleImage &other) const noexcept
  {
    const auto *set = DynamicDowncast<StyleImageSet>(other);
    return set && Equals(*set);
  }

  bool StyleImageSet::Equals(const StyleImageSet &other) const noexcept
  {
    return _candidates == other._candidates && ChoseEqualImages(other);
  }

  css::specified::Image StyleImageSet::ToSpecified(const css::ComputedStyle &style) const noexcept
  {
    css::specified::ImageSet set;
    for (const auto &candidate : _candidates)
    {
      Maybe<css::specified::ImageSetTypeFunction> type;
      if (candidate.MimeType)
      {
        type = css::specified::ImageSetTypeFunction {*candidate.MimeType};
      }
      set.Options->push_back(css::specified::ImageSetOption {
        .Source = candidate.Image->ToSpecified(style),
        .Density = css::specified::Resolution<> {css::ResolutionUnit::Dppx,
                                                 static_cast<double>(candidate.ScaleFactor)},
        .Type = krys::move(type),
      });
    }
    return css::specified::Image {
      css::Indirect<css::specified::ImageSetFunction> {css::specified::ImageSetFunction {krys::move(set)}}};
  }

  ImageCandidate StyleImageSet::ChooseImage(const Document &document) noexcept
  {
    // FIXME: Take the page's zoom and the element's transforms into account as well as the device.
    float deviceScaleFactor = document.DeviceScaleFactor();
    if (_choice && _choiceDeviceScaleFactor == deviceScaleFactor)
    {
      return *_choice;
    }

    // https://drafts.csswg.org/css-images-4/#image-set-notation
    // Candidates with a type the engine can't decode are left out.
    const ImageCandidate *choice = nullptr;
    for (auto index : _byResolution)
    {
      const auto &candidate = _candidates[index];
      if (candidate.MimeType && !img::ImageDecoder::SupportsMimeType(*candidate.MimeType))
      {
        continue;
      }
      // Of several at one resolution, the first is used.
      if (choice && choice->ScaleFactor == candidate.ScaleFactor)
      {
        continue;
      }
      choice = &candidate;
      if (candidate.ScaleFactor >= deviceScaleFactor)
      {
        break;
      }
    }

    // With nothing usable, or only a resolution of 0, there's no image.
    bool usable = choice && choice->ScaleFactor > 0 && !choice->Image->IsInvalidImage();
    _choice = usable ? *choice : ImageCandidate {};
    _choiceDeviceScaleFactor = deviceScaleFactor;
    return *_choice;
  }
}
