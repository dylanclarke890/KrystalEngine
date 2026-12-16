#include "Krystal.Web/CSS/CSSOM/PropertyValueVTable.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Web/CSS/ColorHDR/Specified/Types/DynamicRangeLimitMixFunction.hpp"
#include "Krystal.Web/CSS/CSSOM/PropertyValueVTableFor.hpp"
#include "Krystal.Web/CSS/Properties/PropertyTraits.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/NumberSerialisation.hpp"
#include <utility>

namespace krys::web::css
{
  const PropertyValueVTable &VTableOfProperty(PropertyId id) noexcept
  {
    constexpr auto TableSize = ToUnderlying(LastLogicalGroupProperty) + 1;

    // Indexed by id: the vtable of each property with a specified type (the longhands and custom properties).
    constexpr static auto tables = []<uint16... I>(std::integer_sequence<uint16, I...>)
    {
      Array<const PropertyValueVTable *, TableSize> table {};
      (
        [&]
        {
          if constexpr (requires { typename PropertyTraits<static_cast<PropertyId>(I)>::Specified; })
          {
            table[I] = &PropertyValueVTableFor<PropertySpecified<static_cast<PropertyId>(I)>>;
          }
        }(),
        ...);
      return table;
    }(std::make_integer_sequence<uint16, TableSize> {});

    krys_debug_assert(tables[ToUnderlying(id)]);
    return *tables[ToUnderlying(id)];
  }
}
