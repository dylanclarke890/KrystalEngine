#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/IterationStatus.hpp"
#include "Krystal.Web/CSS/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed custom properties of a style, by name.
  /// @note Copies share their properties until one changes. That one then gets a layer of its own over the
  /// shared ones (its base), so a child that sets a few properties doesn't copy all of its parent's; layers
  /// are kept to a few deep, and a small one is copied outright rather than layered on.
  class CustomPropertyMap final
  {
  private:
    struct Layer;

    // Null when there are no properties.
    RefPtr<Layer> _top;

  public:
    using Visitor = Func<IterationStatus(const CSSOMStringAtom &, const CustomProperty &)>;

    /// @brief An empty map.
    CustomPropertyMap() noexcept;

    CustomPropertyMap(const CustomPropertyMap &) noexcept;

    CustomPropertyMap &operator=(const CustomPropertyMap &) noexcept;

    CustomPropertyMap(CustomPropertyMap &&) noexcept;

    CustomPropertyMap &operator=(CustomPropertyMap &&) noexcept;

    ~CustomPropertyMap() noexcept;

    /// @brief Whether both maps hold the same names with equal values.
    KRYS_NODISCARD bool operator==(const CustomPropertyMap &) const noexcept;

    /// @brief The property named @p name, or null when there's none.
    KRYS_NODISCARD const CustomProperty *Get(const CSSOMStringAtom &name) const noexcept;

    /// @brief Sets the property named @p name, which must differ from its current value.
    void Set(const CSSOMStringAtom &name, Ref<const CustomProperty> value) noexcept;

    /// @brief The number of properties.
    KRYS_NODISCARD uint32 Size() const noexcept;

    /// @brief Whether any property may be animatable; false means none is.
    KRYS_NODISCARD bool MayHaveAnimatableProperties() const noexcept;

    /// @brief Calls @p visitor with each property, in an order that stays the same while the map does, until
    /// it returns `IterationStatus::Done`.
    void ForEach(const Visitor &visitor) const noexcept;

    /// @brief The name of the property @p index steps into `ForEach`'s order, or null past the end.
    KRYS_NODISCARD CSSOMStringAtom NameAt(uint32 index) const noexcept;

  private:
    template <typename TVisitor>
    void Visit(const TVisitor &visitor) const noexcept;
  };
}
