#include "Krystal.Web/SVG/SVGFitToViewBox.hpp"
#include "Krystal.Web/SVG/Elements/SVGElement.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/SVGPropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include "Krystal.Web/SVG/SVGRect.hpp"

namespace krys::web
{
  SVGFitToViewBox::SVGFitToViewBox(SVGElement *contextElement) noexcept
      : _viewBox(SVGAnimatedRect::Create(contextElement)),
        _preserveAspectRatio(SVGAnimatedPreserveAspectRatio::Create(contextElement))
  {
    static bool didRegistration = false;
    if (!didRegistration) KRYS_UNLIKELY
    {
      didRegistration = true;
      PropertyRegistry::RegisterProperty<&SVGFitToViewBox::_viewBox>(SVGNames::ViewBoxAttr());
      PropertyRegistry::RegisterProperty<&SVGFitToViewBox::_preserveAspectRatio>(
        SVGNames::PreserveAspectRatioAttr());
    }
  }

  bool SVGFitToViewBox::IsKnownAttribute(const QualifiedName &attributeName) noexcept
  {
    return PropertyRegistry::IsKnownAttribute(attributeName);
  }

  DOMString SVGFitToViewBox::ViewBoxString() const noexcept
  {
    return SVGPropertyTraits<RectF>::ToString(ViewBox());
  }

  bool SVGFitToViewBox::ParseAttribute(const QualifiedName &name, Maybe<DOMStringView> value) noexcept
  {
    if (name == SVGNames::ViewBoxAttr())
    {
      // An invalid view box is as if the attribute weren't specified.
      auto viewBox = value ? ParseViewBox(*value) : Maybe<RectF> {};
      _viewBox->SetBaseValInternal(viewBox.value_or(RectF {}));
      _isViewBoxValid = viewBox.has_value();
      return true;
    }

    if (name == SVGNames::PreserveAspectRatioAttr())
    {
      _preserveAspectRatio->SetBaseValInternal(
        svg::PreserveAspectRatio::FromAttribute(value.value_or(DOMStringView {})));
      return true;
    }

    return false;
  }

  Maybe<RectF> SVGFitToViewBox::ParseViewBox(DOMStringView value) noexcept
  {
    (void)svg::SkipWhitespace(value);
    Maybe<float> numbers[4];
    for (size_t i = 0; i < 4; ++i)
    {
      numbers[i] = svg::ParseNumber(value, i < 3 ? svg::SuffixSkippingPolicy::Skip
                                                 : svg::SuffixSkippingPolicy::DontSkip);
      if (!numbers[i])
      {
        return null;
      }
    }
    (void)svg::SkipWhitespace(value);
    if (!value.empty() || *numbers[2] < 0 || *numbers[3] < 0)
    {
      return null;
    }
    return RectF {*numbers[0], *numbers[1], *numbers[2], *numbers[3]};
  }
}
