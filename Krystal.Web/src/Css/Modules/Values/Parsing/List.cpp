#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css::parse_property
{
  Ref<Value> InitialListItem(PropertyId property) noexcept
  {
    // A value's references aren't counted atomically, so each thread has its own.
    thread_local HashMap<PropertyId, Ref<Value>> items;
    if (auto it = items.find(property); it != items.end())
    {
      return it->second;
    }
    auto value = PropertyParser::ParseStylePropertyLonghand(
      property, CSSOMString {InitialValueTextForLonghand(property)}, UASheetParserContext());
    krys_assert(value);
    return items.emplace(property, ListItems(*value)[0]).first->second;
  }
}
