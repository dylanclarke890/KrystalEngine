#pragma once

#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/DataRef.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"

namespace krys::web::css::computed
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class InheritedData final : public RefCounted<InheritedData>
  {
  public:
    Colour Color;

    KRYS_NODISCARD static Ref<InheritedData> Create() noexcept;

    KRYS_NODISCARD Ref<InheritedData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const InheritedData &) const noexcept;

  private:
    InheritedData() noexcept;

    InheritedData(const InheritedData &other) noexcept;
  };
}
