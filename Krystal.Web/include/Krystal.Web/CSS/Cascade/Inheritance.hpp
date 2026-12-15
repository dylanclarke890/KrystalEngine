#pragma once

namespace krys::web::css
{
  class ComputedStyle;

  /// @brief How a style takes values from its parent: the inherited properties, and the properties that
  /// aren't inherited but that anonymous boxes take from their parent box.
  /// @see https://drafts.csswg.org/css-cascade-5/#inheriting
  class Inheritance
  {
  public:
    /// @brief Shares the inherited properties of @p parent.
    static void Inherit(ComputedStyle &style, const ComputedStyle &parent) noexcept;

    /// @brief Copies the properties inherited through the fast path (`inherited-fast-path`) from @p parent,
    /// for when they're the only inherited ones that changed.
    static void InheritFastPath(ComputedStyle &style, const ComputedStyle &parent) noexcept;

    /// @brief Inherits from @p parent like `Inherit`, but keeps the style's inherited custom properties.
    static void InheritIgnoringCustomProperties(ComputedStyle &style, const ComputedStyle &parent) noexcept;

    /// @brief Takes @p parent's `unicode-bidi`, which isn't inherited, for an anonymous box.
    static void InheritUnicodeBidi(ComputedStyle &style, const ComputedStyle &parent) noexcept;

    /// @brief Shares @p parent's multi-column properties, which aren't inherited, for an anonymous box.
    static void InheritColumnProperties(ComputedStyle &style, const ComputedStyle &parent) noexcept;
  };
}
