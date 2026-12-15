#include "Krystal.Web/Css/Images/Specified/Image.hpp"
#include "Krystal.Web/Css/FilterEffects/Specified/Filter.hpp"
#include "Krystal.Web/Css/Images/ImagesParsing.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Primitives.hpp"
#include "Krystal.Web/Css/Values/Parsing/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/Numbers/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Internals/VariantLike.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"

namespace krys::web::css::specified
{
  Image ImageAtUrl(net::Url url, CSSOMStringAtom initiatorType) noexcept
  {
    CSSOMString text {url.String()};
    return Image {
      ImageUrl {.Location = Url {.Specified = krys::move(text), .Resolved = krys::move(url), .Modifiers = {}},
                .InitiatorType = krys::move(initiatorType)}};
  }
}

namespace krys::web::css::traits
{
  void Serialise<specified::ImageUrl>::operator()(StringBuilder &builder,
                                                  const specified::ImageUrl &value) noexcept
  {
    if (!value.IsInvalid())
    {
      css::Serialise(builder, value.Location);
    }
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::Image> Parse<specified::Image>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                              const NumberParsingOptions &) noexcept
  {
    return parse_property::ConsumeImage(tokens, state);
  }

  Maybe<specified::CrossFadeImage>
    Parse<specified::CrossFadeImage>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                 const NumberParsingOptions &options) noexcept
  {
    using Weight = specified::Percentage<ClosedPercentageRange>;

    auto copy = tokens;
    auto weight = css::Parse<Weight>(copy, state, options);
    auto source = css::Parse<decltype(specified::CrossFadeImage::Source)>(copy, state, options);
    if (!source)
    {
      return null;
    }
    if (!weight)
    {
      weight = css::Parse<Weight>(copy, state, options);
    }

    tokens = copy;
    return specified::CrossFadeImage {.Source = krys::move(*source), .Weight = krys::move(weight)};
  }

  Maybe<specified::FilterImage>
    Parse<specified::FilterImage>::operator()(TokenRange &tokens, PropertyParserState &state,
                                              const NumberParsingOptions &) noexcept
  {
    using enum parse_property::AllowedImageType;

    auto copy = tokens;
    auto source =
      parse_property::ConsumeImage(copy, state, {UrlFunction, RawStringAsUrl, ImageSet, GeneratedImage});
    if (!source || !parse_property::ConsumeComma(copy))
    {
      return null;
    }
    auto filter = css::Parse<specified::Filter>(copy, state);
    if (!filter || filter->IsNone())
    {
      return null;
    }

    tokens = copy;
    return specified::FilterImage {.Source = krys::move(*source), .Effects = krys::move(*filter)};
  }
}
