#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Web/SVG/Properties/Property.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwner.hpp"

namespace krys::web::svg::tests
{
  /// @brief An owner that records the properties whose changes are committed to it, standing in for an
  /// element.
  struct RecordingPropertyOwner final : public svg::PropertyOwner
  {
    List<svg::Property *> Committed;

    void CommitPropertyChange(svg::Property *property) noexcept override
    {
      Committed.push_back(property);
    }
  };
}
