#include "Krystal.Web/Css/Values/Parsing/Properties/ShorthandResult.hpp"

namespace krys::web::css
{
  void ShorthandResult::Add(PropertyId longhand, Maybe<Property> property, IsImplicit implicit) noexcept
  {
    AddFromShorthand(State.CurrentProperty, longhand, krys::move(property), implicit);
  }

  void ShorthandResult::AddLonghandsOf(PropertyId shorthand, const Maybe<Property> &property) noexcept
  {
    for (auto longhand : ShorthandForProperty(shorthand))
    {
      AddFromShorthand(shorthand, longhand, property, IsImplicit::No);
    }
  }

  void ShorthandResult::AddFromShorthand(PropertyId shorthand, PropertyId longhand, Maybe<Property> property,
                                         IsImplicit implicit) noexcept
  {
    auto added = property ? property->WithId(longhand) : Property::CreateImplicitInitial(longhand);
    added.SetImportant(State.Important);
    added.SetImplicit(added.IsImplicitInitial() ? IsImplicit::Yes : implicit);
    auto shorthands = MatchingShorthandsForLonghand(longhand);
    added.SetShorthandIndex(shorthands.size() > 1uz ? IndexOfShorthandForLonghand(shorthand, shorthands)
                                                    : uint8 {0u});
    ParsedProperties.push_back(krys::move(added));
  }
}
