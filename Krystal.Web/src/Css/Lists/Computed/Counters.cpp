#include "Krystal.Web/Css/Lists/Computed/Counters.hpp"
#include <algorithm>

namespace krys::web::css::computed
{
  namespace
  {
    KRYS_NODISCARD Maybe<int32> ValueOfCounter(const CounterDirectives &directives,
                                               CSSOMStringView name) noexcept
    {
      for (const auto &directive : directives)
      {
        if (directive.Name.View() == name)
        {
          return directive.Value;
        }
      }
      return null;
    }
  }

  CounterEffects Counters::EffectsOn(CSSOMStringView name) const noexcept
  {
    return {
      .Reset = ValueOfCounter(Reset, name),
      .Increment = ValueOfCounter(Increment, name),
      .Set = ValueOfCounter(Set, name),
    };
  }

  List<CSSOMStringAtom> Counters::Names() const noexcept
  {
    List<CSSOMStringAtom> names;
    for (const auto *directives : {&Reset, &Increment, &Set})
    {
      for (const auto &directive : *directives)
      {
        if (!std::ranges::contains(names, directive.Name))
        {
          names.push_back(directive.Name);
        }
      }
    }
    return names;
  }
}
