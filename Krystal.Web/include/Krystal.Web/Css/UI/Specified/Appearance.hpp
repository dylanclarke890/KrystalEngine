#pragma once

#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Specified/Combinators/OneOf.hpp"

namespace krys::web::css::specified
{
  /// @grammar <'appearance'> = none | auto | base | base-select | <compat-auto> | <compat-special>
  /// @see https://drafts.csswg.org/css-ui-4/#propdef-appearance
  struct Appearance
      : OneOf<keywords::None, keywords::Auto, keywords::Base, keywords::BaseSelect, keywords::Checkbox,
              keywords::Radio, keywords::Button, keywords::Listbox, keywords::Menulist,
              keywords::MenulistButton, keywords::Meter, keywords::ProgressBar, keywords::Searchfield,
              keywords::Textarea, keywords::Textfield>
  {
    using OneOf::OneOf;
  };
}
