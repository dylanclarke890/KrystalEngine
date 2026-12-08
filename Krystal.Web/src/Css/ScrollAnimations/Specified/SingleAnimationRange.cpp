#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRange.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRangeEnd.hpp"
#include "Krystal.Web/Css/ScrollAnimations/Specified/SingleAnimationRangeStart.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/Ident.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Specified/Number.hpp"
#include "Krystal.Web/Css/Values/Specified/NumberSerialisation.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  ValueId SingleAnimationRange::NameKeyword() const noexcept
  {
    return krys::SwitchOn(
      Value, [](keywords::Normal) { return ValueId::Normal; },
      [](const LengthPercentage<> &) { return ValueId::Invalid; }, [](const NamedAnimationRange &named)
      { return krys::SwitchOn(named.Name, [](auto keyword) { return keyword.Value; }); });
  }
}

namespace krys::web::css
{
  KRYS_NODISCARD static Maybe<specified::SingleAnimationRange>
    ParseRange(TokenRange &tokens, PropertyParserState &state,
               const specified::LengthPercentage<> &defaultOffset) noexcept
  {
    using LengthPercentage = specified::LengthPercentage<>;
    if (parse_property::ConsumeIdent<ValueId::Normal>(tokens))
    {
      return specified::SingleAnimationRange {keywords::Normal {}};
    }

    if (auto name = Parse<specified::TimelineRangeName>(tokens, state))
    {
      specified::NamedAnimationRange named {.Name = krys::move(*name)};
      if (auto offset = Parse<LengthPercentage>(tokens, state))
      {
        // The edge's default offset is left out.
        if (*offset != defaultOffset)
        {
          named.Offset = krys::move(*offset);
        }
      }
      return specified::SingleAnimationRange {krys::move(named)};
    }

    if (auto offset = Parse<LengthPercentage>(tokens, state))
    {
      return specified::SingleAnimationRange {krys::move(*offset)};
    }
    return null;
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::SingleAnimationRangeStart>
    Parse<specified::SingleAnimationRangeStart>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                            const NumberParsingOptions &) noexcept
  {
    auto range = ParseRange(tokens, state, specified::LengthPercentage<> {0_css_percentage});
    return range ? Maybe<specified::SingleAnimationRangeStart> {specified::SingleAnimationRangeStart {
                     krys::move(*range)}}
                 : null;
  }

  Maybe<specified::SingleAnimationRangeEnd>
    Parse<specified::SingleAnimationRangeEnd>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                          const NumberParsingOptions &) noexcept
  {
    auto range = ParseRange(tokens, state, specified::LengthPercentage<> {100_css_percentage});
    return range ? Maybe<specified::SingleAnimationRangeEnd> {specified::SingleAnimationRangeEnd {
                     krys::move(*range)}}
                 : null;
  }
}
