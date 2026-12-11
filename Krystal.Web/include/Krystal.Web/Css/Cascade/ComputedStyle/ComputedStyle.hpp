#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties.hpp"

namespace krys::web::css
{
  /// @brief A computed style: the generated property accessors and operations on the whole style, plus the
  /// operations the cascade and the style adjuster use on parts of it.
  class ComputedStyle : public ComputedStyleProperties
  {
  public:
#pragma region Inheriting and copying parts

    /// @brief Inherits from @p parent like `InheritFrom`, but keeps the inherited custom properties.
    void InheritIgnoringCustomPropertiesFrom(const ComputedStyle &parent) noexcept;

    /// @brief Takes @p parent's `unicode-bidi`, which isn't inherited, for an anonymous box.
    void InheritUnicodeBidiFrom(const ComputedStyle &parent) noexcept;

    /// @brief Shares @p parent's multi-column properties, which aren't inherited, for an anonymous box.
    inline void InheritColumnPropertiesFrom(const ComputedStyle &parent) noexcept;

    /// @brief Takes @p other's `content` when it has content to generate.
    void CopyContentFrom(const ComputedStyle &other) noexcept;

    /// @brief Takes the record of which pseudo-elements @p other has styles for.
    void CopyPseudoElementBitsFrom(const ComputedStyle &other) noexcept;

#pragma endregion

#pragma region Comparing parts

    /// @brief Whether the properties that aren't inherited but that descendants' used values depend on
    /// (`align-items`, `justify-items` and the used appearance) are the same.
    KRYS_NODISCARD bool
      DescendantAffectingNonInheritedPropertiesEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD bool BorderAndBackgroundEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD inline bool ContainerTypeAndNamesEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD inline bool ColumnSpanEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD inline bool ScrollPaddingEqual(const ComputedStyle &other) const noexcept;

    KRYS_NODISCARD inline bool FontCascadeEqual(const ComputedStyle &other) const noexcept;

#pragma endregion

#pragma region Adjusting

    /// @brief Scales the style by @p scale about its top left corner, for the page scale.
    void SetPageScaleTransform(float scale) noexcept;

    /// @brief Adds @p line to the text decorations in effect, which descendants inherit.
    inline void AddToTextDecorationLineInEffect(computed::TextDecorationLine line) noexcept;

    /// @brief Adds `auto` to `contain-intrinsic-width`, as `content-visibility: auto` does.
    inline void ContainIntrinsicWidthAddAuto() noexcept;

    /// @brief Adds `auto` to `contain-intrinsic-height`, as `content-visibility: auto` does.
    inline void ContainIntrinsicHeightAddAuto() noexcept;

    inline void SetGridAutoFlowDirection(computed::GridAutoFlow::Direction direction) noexcept;

    // These prepare each coordinated value list for use: its lists repeated to the length of its base list.

    void AdjustAnimations() noexcept;

    void AdjustTransitions() noexcept;

    void AdjustBackgroundLayers() noexcept;

    void AdjustMaskLayers() noexcept;

    /// @brief Creates the scroll timelines `scroll-timeline-name` and `scroll-timeline-axis` describe.
    void AdjustScrollTimelines() noexcept;

    /// @brief Creates the view timelines the `view-timeline-*` properties describe.
    void AdjustViewTimelines() noexcept;

#pragma endregion

#pragma region Line height

    /// @brief The used line height, in pixels.
    KRYS_NODISCARD float ComputedLineHeight() const noexcept;

    /// @brief The line height @p lineHeight gives with this style's font, in pixels.
    KRYS_NODISCARD float ComputeLineHeight(const computed::LineHeight &lineHeight) const noexcept;

#pragma endregion

    /// @brief The used `z-index` a style starts with.
    KRYS_NODISCARD constexpr static computed::ZIndex InitialUsedZIndex() noexcept;

  protected:
    explicit ComputedStyle(CreateDefaultStyleTag tag) noexcept;

    ComputedStyle(const ComputedStyle &other, CloneTag tag) noexcept;

    ComputedStyle(ComputedStyle &a, ComputedStyle &&b) noexcept;

    ComputedStyle(ComputedStyle &&) noexcept;

    ComputedStyle &operator=(ComputedStyle &&) noexcept;
  };
}
