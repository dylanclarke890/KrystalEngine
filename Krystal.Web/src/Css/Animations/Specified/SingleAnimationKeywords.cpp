#include "Krystal.Web/Css/Animations/Specified/SingleAnimationKeywords.hpp"
#include "Krystal.Web/Css/Values/Traits/ParseDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationComposition>>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationDirection>>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationFillMode>>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationPlayState>>;

  template Maybe<css::specified::SingleAnimationComposition>
    Parse<css::specified::SingleAnimationComposition>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::SingleAnimationDirection>
    Parse<css::specified::SingleAnimationDirection>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::SingleAnimationFillMode>
    Parse<css::specified::SingleAnimationFillMode>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::SingleAnimationPlayState>
    Parse<css::specified::SingleAnimationPlayState>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationComposition>>
    ParseList<css::specified::SingleAnimationComposition>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationDirection>>
    ParseList<css::specified::SingleAnimationDirection>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationFillMode>>
    ParseList<css::specified::SingleAnimationFillMode>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationPlayState>>
    ParseList<css::specified::SingleAnimationPlayState>(TokenRange &, PropertyParserState &) noexcept;
}
