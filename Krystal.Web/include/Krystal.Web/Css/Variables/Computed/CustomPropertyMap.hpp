#pragma once

#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/IterationStatus.hpp"
#include "Krystal.Web/Css/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Variables/Computed/CustomProperty.hpp"

namespace krys::web::css::computed
{
  /// @brief The computed custom properties of a style, by name.
  /// @note Styles share a map until one changes it. A copy is a layer of its own properties over the map it
  /// was copied from (its base), so a child that sets a few properties doesn't copy all of its parent's;
  /// layers are kept to a few deep, and a small map is copied outright rather than layered on.
  class CustomPropertyMap final : public RefCounted<CustomPropertyMap>
  {
  private:
    RefPtr<const CustomPropertyMap> _base;
    // The properties set on this layer, each of which hides its name in the layers below.
    HashMap<CSSOMStringAtom, Ref<const CustomProperty>> _own;
    // The number of distinct names over every layer.
    uint32 _size {0};
    // The number of layers below this one.
    uint8 _depth {0};
    bool _mayHaveAnimatableProperties {false};
#if KRYS_DEBUG
    // Whether another map is layered on this one, which must then not change.
    mutable bool _isBase {false};
#endif

  public:
    using Visitor = Func<IterationStatus(const CSSOMStringAtom &, const CustomProperty &)>;

    /// @brief Creates an empty map.
    KRYS_NODISCARD static Ref<CustomPropertyMap> Create() noexcept;

    /// @brief Creates a map with this one's properties, to change without changing this one.
    KRYS_NODISCARD Ref<CustomPropertyMap> Copy() const noexcept;

    /// @brief Whether both maps hold the same names with equal values.
    KRYS_NODISCARD bool operator==(const CustomPropertyMap &) const noexcept;

    /// @brief The property named @p name, or null when there's none.
    KRYS_NODISCARD const CustomProperty *Get(const CSSOMStringAtom &name) const noexcept;

    /// @brief Sets the property named @p name, which must differ from its current value.
    void Set(const CSSOMStringAtom &name, Ref<const CustomProperty> value) noexcept;

    /// @brief The number of properties.
    KRYS_NODISCARD uint32 Size() const noexcept
    {
      return _size;
    }

    /// @brief Whether any property may be animatable; false means none is.
    KRYS_NODISCARD bool MayHaveAnimatableProperties() const noexcept
    {
      return _mayHaveAnimatableProperties;
    }

    /// @brief Calls @p visitor with each property, in an order that stays the same while the map does, until
    /// it returns `IterationStatus::Done`.
    void ForEach(const Visitor &visitor) const noexcept;

    /// @brief The name of the property @p index steps into `ForEach`'s order, or null past the end.
    KRYS_NODISCARD CSSOMStringAtom NameAt(uint32 index) const noexcept;

  private:
    CustomPropertyMap() noexcept = default;

    template <typename TVisitor>
    void Visit(const TVisitor &visitor) const noexcept;
  };
}
