#include "Krystal.Web/Css/Modules/Animations/Specified/SingleAnimationKeywords.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/SpecifiedDefinitions.hpp"

namespace krys::web::css
{
  template struct SpecifiedType<specified::SingleAnimationComposition>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationComposition>>;
  template struct SpecifiedType<specified::SingleAnimationDirection>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationDirection>>;
  template struct SpecifiedType<specified::SingleAnimationFillMode>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationFillMode>>;
  template struct SpecifiedType<specified::SingleAnimationPlayState>;
  template struct SpecifiedType<CommaSeparatedList<specified::SingleAnimationPlayState>>;
}

namespace krys::web::css::parse_property
{
  template Maybe<css::specified::SingleAnimationComposition>
    ConsumeSpecified<css::specified::SingleAnimationComposition>(TokenRange &,
                                                                 PropertyParserState &) noexcept;

  template Maybe<css::specified::SingleAnimationDirection>
    ConsumeSpecified<css::specified::SingleAnimationDirection>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::SingleAnimationFillMode>
    ConsumeSpecified<css::specified::SingleAnimationFillMode>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<css::specified::SingleAnimationPlayState>
    ConsumeSpecified<css::specified::SingleAnimationPlayState>(TokenRange &, PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationComposition>>
    ConsumeSpecifiedList<css::specified::SingleAnimationComposition>(TokenRange &,
                                                                     PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationDirection>>
    ConsumeSpecifiedList<css::specified::SingleAnimationDirection>(TokenRange &,
                                                                   PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationFillMode>>
    ConsumeSpecifiedList<css::specified::SingleAnimationFillMode>(TokenRange &,
                                                                  PropertyParserState &) noexcept;

  template Maybe<CommaSeparatedList<css::specified::SingleAnimationPlayState>>
    ConsumeSpecifiedList<css::specified::SingleAnimationPlayState>(TokenRange &,
                                                                   PropertyParserState &) noexcept;
}
