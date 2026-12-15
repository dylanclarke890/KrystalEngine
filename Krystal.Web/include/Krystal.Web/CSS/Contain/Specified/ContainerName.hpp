#pragma once

#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Contain/Specified/Types/SingleContainerName.hpp"
#include "Krystal.Web/CSS/Values/Generic/ListOrNone.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'container-name'> = none | <custom-ident>+
  /// @see https://drafts.csswg.org/css-conditional-5/#propdef-container-name
  struct ContainerName : ListOrNone<SpaceSeparated<SmallList<SingleContainerName, 0>>>
  {
    using ListOrNone::ListOrNone;
  };
}
