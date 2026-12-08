#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserResult.hpp"

namespace krys::web::css
{
  void PropertyParserResult::AddProperty(Property property) noexcept
  {
    ParsedProperties.emplace_back(krys::move(property));
  }

  void PropertyParserResult::AddProperty(KRYS_MAYBE_UNUSED PropertyParserState &state, PropertyId longhand,
                                         PropertyId currentShorthand, Maybe<Property> property,
                                         IsImportant important, IsImplicit implicit) noexcept
  {
    // Allow anything to be set from a shorthand (e.g. the CSS all property always sets everything,
    // regardless of whether the longhands are enabled), and allow internal properties as we use
    // them to handle certain DOM-exposed values.
    krys_debug_assert(IsExposed(longhand, state.Context.PropertySettings)
                      || currentShorthand != PropertyId::Invalid || IsInternal(longhand));
    krys_debug_assert(property || currentShorthand != PropertyId::Invalid);

    auto added = property ? property->WithId(longhand) : Property::CreateImplicitInitial(longhand);
    added.SetImportant(important);
    added.SetImplicit(added.IsImplicitInitial() ? IsImplicit::Yes : implicit);
    if (currentShorthand != PropertyId::Invalid)
    {
      auto shorthands = MatchingShorthandsForLonghand(longhand);
      added.SetShorthandIndex(
        shorthands.size() > 1uz ? IndexOfShorthandForLonghand(currentShorthand, shorthands) : uint8 {0u});
    }
    AddProperty(krys::move(added));
  }

  void PropertyParserResult::AddPropertyForAllLonghandsOfShorthand(PropertyParserState &state,
                                                                   PropertyId shorthand,
                                                                   const Maybe<Property> &property,
                                                                   IsImportant important,
                                                                   IsImplicit implicit) noexcept
  {
    for (auto longhand : ShorthandForProperty(shorthand))
    {
      AddProperty(state, longhand, shorthand, property, important, implicit);
    }
  }

  void PropertyParserResult::AddPropertyForCurrentShorthand(PropertyParserState &state, PropertyId longhand,
                                                            Maybe<Property> property,
                                                            IsImplicit implicit) noexcept
  {
    AddProperty(state, longhand, state.CurrentProperty, krys::move(property), state.Important, implicit);
  }
}
