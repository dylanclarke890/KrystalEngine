#include "Krystal.Web/Css/Modules/Values/Parsing/List.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Web/Css/Modules/Syntax/ParserContext.hpp"
#include "Krystal.Web/Css/Modules/Values/PropertyParser.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css::parse_property
{
  Property CreateInitialItemProperty(PropertyId property) noexcept
  {
    // A value's references aren't counted atomically, so each thread has its own.
    thread_local HashMap<PropertyId, Property> initialProperties;
    if (auto it = initialProperties.find(property); it != initialProperties.end())
    {
      return it->second;
    }
    auto initialProperty = PropertyParser::ParseStylePropertyLonghand(
      property, CSSOMString {InitialValueTextForLonghand(property)}, UASheetParserContext());
    krys_assert(initialProperty && initialProperty->IsList() && initialProperty->ItemCount() == 1uz);
    return initialProperties.emplace(property, krys::move(*initialProperty)).first->second;
  }

  void AppendItems(Maybe<Property> &list, Property item) noexcept
  {
    if (list)
    {
      list->AppendItems(item);
    }
    else
    {
      list = krys::move(item);
    }
  }
}
