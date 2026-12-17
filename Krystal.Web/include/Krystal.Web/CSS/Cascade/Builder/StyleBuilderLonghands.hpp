#pragma once

#include "Krystal.Web/CSS/Properties/PropertyId.hpp"

namespace krys::web::css
{
  enum class ApplyValueType : uint8;
  class Property;
  class StyleBuilderState;
}

namespace krys::web::css
{
  /// @brief Applies longhand @p id's initial, inherited or specified value from @p declaration to the style
  /// being built, as `StyleBuilderLonghand<id>` describes.
  void ApplyLonghand(PropertyId id, StyleBuilderState &, const Property &declaration,
                     ApplyValueType) noexcept;

  /// @brief How the style builder applies property `Id`. The generated `StyleBuilderLonghandTraits.hpp`
  /// specialises it for every property id with one of the kinds below, and may add:
  /// - `HasExplicitlySet` and `SetHasExplicitlySet`, the style's flag that a value set the property, with
  ///   `ExplicitlySetOnlyByValues` when initial and inherit leave it alone (inherited properties).
  /// - `AffectsFont`: the font depends on the property, though the font description doesn't hold it.
  /// - `DisallowsInheritanceFastPath`: applying the property stops descendants inheriting by the fast path.
  /// - `CustomApplyInitial`, `CustomApplyInherit` and `CustomApplyValue`: `StyleBuilderCustom` functions that
  ///   apply that kind of value instead.
  template <PropertyId Id>
  struct StyleBuilderLonghand;

  /// @brief A property the builder doesn't apply itself: `Invalid`, and logical properties and cascade
  /// aliases, which apply as the properties they map to.
  struct UnappliedLonghand
  {
  };

  /// @brief A property the builder is never given: shorthands, which are expanded when parsed, and custom
  /// properties, which it applies separately.
  struct UnexpectedLonghand
  {
  };

  /// @brief A longhand held in the style, read with @p TGet and written with @p TSet.
  template <typename TComputed, auto TGet, auto TSet, auto TInitial>
  struct StoredLonghand
  {
    using Computed = TComputed;

    constexpr static auto Get = TGet;
    constexpr static auto Set = TSet;
    constexpr static auto Initial = TInitial;
  };

  /// @brief A longhand held in the font description, written through the builder state's
  /// @p TSetFontDescription so the font is updated.
  template <typename TComputed, auto TGet, auto TSetFontDescription, auto TInitial>
  struct FontLonghand
  {
    using Computed = TComputed;

    constexpr static auto Get = TGet;
    constexpr static auto SetFontDescription = TSetFontDescription;
    constexpr static auto Initial = TInitial;
  };

  /// @brief A longhand whose value is a list with an item in each layer of a coordinated value list, such as
  /// the background layers. @p TAccessorId names the layers' accessors for it.
  template <PropertyId TAccessorId, typename TItem, typename TList, auto TEnsureList, auto TGetList>
  struct CoordinatedListLonghand
  {
    using Item = TItem;
    using List = TList;

    constexpr static PropertyId AccessorId = TAccessorId;
    constexpr static auto EnsureList = TEnsureList;
    constexpr static auto GetList = TGetList;
  };

  /// @brief A longhand that `StyleBuilderCustom` applies entirely.
  template <auto TApplyInitial, auto TApplyInherit, auto TApplyValue>
  struct CustomLonghand
  {
    constexpr static auto CustomApplyInitial = TApplyInitial;
    constexpr static auto CustomApplyInherit = TApplyInherit;
    constexpr static auto CustomApplyValue = TApplyValue;
  };
}
