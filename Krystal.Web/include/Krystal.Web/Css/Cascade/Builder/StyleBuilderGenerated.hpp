#pragma once

#include "Krystal.Web/Css/Properties/PropertyId.hpp"

namespace krys::web::css
{
  class Property;
}

namespace krys::web::css
{
  enum class ApplyValueType : uint8;
  class StyleBuilderState;

  /// @brief Applies a longhand's initial, inherited or specified value to the style being built.
  class StyleBuilderGenerated
  {
  public:
    static void ApplyProperty(css::PropertyId, StyleBuilderState &, const css::Property &,
                              ApplyValueType) noexcept;
  };
}
