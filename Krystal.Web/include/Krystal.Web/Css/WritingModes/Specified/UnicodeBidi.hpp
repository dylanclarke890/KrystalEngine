#pragma once

#include "Krystal.Web/Css/WritingModes/Generic/UnicodeBidi.hpp"

namespace krys::web::css::specified
{
  // <'unicode-bidi'> = normal | embed | isolate | bidi-override | isolate-override | plaintext
  // https://www.w3.org/TR/css-writing-modes-3/#propdef-unicode-bidi
  using UnicodeBidi = css::UnicodeBidi;
}
