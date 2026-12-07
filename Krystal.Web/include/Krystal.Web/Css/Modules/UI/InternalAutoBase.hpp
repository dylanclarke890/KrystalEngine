#pragma once

#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"

namespace krys::web::css
{
  // -internal-auto-base() = -internal-auto-base( <auto value>, <base value> )
  /// @brief The declarations the UA style sheet gives a property for `appearance: auto`, and for its base
  /// appearances.
  class InternalAutoBase final : public RefCounted<InternalAutoBase>
  {
  private:
    const Property _auto;
    const Property _base;

    InternalAutoBase(Property &&autoProperty, Property &&baseProperty) noexcept
        : _auto(krys::move(autoProperty)), _base(krys::move(baseProperty))
    {
    }

  public:
    KRYS_NODISCARD static Ref<InternalAutoBase> Create(Property autoProperty, Property baseProperty) noexcept
    {
      return AdoptRef(*new InternalAutoBase(krys::move(autoProperty), krys::move(baseProperty)));
    }

    KRYS_NODISCARD const Property &Auto() const noexcept
    {
      return _auto;
    }

    KRYS_NODISCARD const Property &Base() const noexcept
    {
      return _base;
    }

    KRYS_NODISCARD CSSOMString CssText(const SerialisationContext &context) const noexcept;

    KRYS_NODISCARD bool operator==(const InternalAutoBase &other) const noexcept
    {
      return _auto.HasSameValueAs(other._auto) && _base.HasSameValueAs(other._base);
    }
  };
}
