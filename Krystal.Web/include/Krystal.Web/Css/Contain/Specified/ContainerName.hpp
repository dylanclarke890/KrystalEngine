#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Generic/CustomIdentifierExcluding.hpp"
#include "Krystal.Web/Css/Values/Modifiers/Separated.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  // <single-container-name> = <custom-ident excluding=none,and,or,not>
  // https://drafts.csswg.org/css-conditional-5/#typedef-container-name
  using SingleContainerName =
    CustomIdentifierExcluding<keywords::None, keywords::And, keywords::Or, keywords::Not>;

  // <'container-name'> = none | <single-container-name>+
  // https://drafts.csswg.org/css-conditional-5/#propdef-container-name
  struct ContainerName : OneOf<keywords::None, SpaceSeparated<SmallList<SingleContainerName, 0>>>
  {
    using OneOf::OneOf;
  };
}
