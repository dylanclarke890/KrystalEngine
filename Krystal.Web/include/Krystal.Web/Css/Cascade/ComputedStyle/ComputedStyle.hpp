#pragma once

#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyleProperties.hpp"

namespace krys::web::css
{
  /// @brief A computed style: the generated property accessors and operations on the whole style, plus the
  /// operations the cascade and the style adjuster use on parts of it.
  class ComputedStyle final : public ComputedStyleProperties
  {
  public:
    explicit ComputedStyle(CreateDefaultStyleTag tag) noexcept;

    ComputedStyle(const ComputedStyle &other, CloneTag tag) noexcept;

    ComputedStyle(ComputedStyle &&) noexcept;

    ComputedStyle &operator=(ComputedStyle &&) noexcept;

#pragma region Creating and copying

    /// @brief The style every element starts from: all initial values.
    KRYS_NODISCARD static ComputedStyle &DefaultStyleSingleton() noexcept;

    /// @brief A style with the initial values.
    KRYS_NODISCARD static ComputedStyle Create() noexcept;

    KRYS_NODISCARD static UniquePtr<ComputedStyle> CreatePtr() noexcept;

    /// @brief A style with the initial values, including those of the custom properties @p registry
    /// registers.
    KRYS_NODISCARD static UniquePtr<ComputedStyle>
      CreatePtrWithRegisteredInitialValues(const CustomPropertyRegistry &registry) noexcept;

    /// @brief A copy of @p style, sharing its data until either is written, without its pseudo-element
    /// styles.
    KRYS_NODISCARD static ComputedStyle Clone(const ComputedStyle &style) noexcept;

    /// @brief A copy of @p style, with copies of its pseudo-element styles.
    KRYS_NODISCARD static ComputedStyle CloneIncludingPseudoElements(const ComputedStyle &style) noexcept;

    KRYS_NODISCARD static UniquePtr<ComputedStyle> ClonePtr(const ComputedStyle &style) noexcept;

    /// @brief This style with @p newStyle's data swapped in, sharing what's equal so that the data in use
    /// stays shared.
    KRYS_NODISCARD ComputedStyle Replace(ComputedStyle &&newStyle) noexcept;

    /// @brief Adds copies of @p other's pseudo-element styles.
    void CopyPseudoElementsFrom(const ComputedStyle &other) noexcept;

#pragma endregion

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

#pragma region Writing-mode-relative values

    // The border sides in the flow-relative directions of @p writingMode, or of the style's own.

    KRYS_NODISCARD const computed::BorderSide &BorderBefore(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD const computed::BorderSide &BorderAfter(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD const computed::BorderSide &BorderStart(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD const computed::BorderSide &BorderEnd(WritingMode writingMode) const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderBefore() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderAfter() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderStart() const noexcept;

    KRYS_NODISCARD inline const computed::BorderSide &BorderEnd() const noexcept;

    /// @brief The term of `aspect-ratio` for the inline size.
    KRYS_NODISCARD inline computed::Number<NonNegative> AspectRatioLogicalWidth() const noexcept;

    /// @brief The term of `aspect-ratio` for the block size.
    KRYS_NODISCARD inline computed::Number<NonNegative> AspectRatioLogicalHeight() const noexcept;

    /// @brief The ratio of the inline size to the block size; `aspect-ratio` must have a ratio.
    KRYS_NODISCARD inline double LogicalAspectRatio() const noexcept;

    /// @brief The box the aspect ratio sizes: the content box for `auto && <ratio>`, which only applies to
    /// boxes without a natural aspect ratio.
    KRYS_NODISCARD inline computed::BoxSizing BoxSizingForAspectRatio() const noexcept;

    // The grid properties for the columns or the rows.

    KRYS_NODISCARD inline const computed::GapGutter &Gap(GridTrackSizingDirection direction) const noexcept;

    KRYS_NODISCARD inline const computed::GridTrackSizes &
      GridAutoList(GridTrackSizingDirection direction) const noexcept;

    KRYS_NODISCARD inline const computed::GridTemplateList &
      GridTemplateList(GridTrackSizingDirection direction) const noexcept;

    KRYS_NODISCARD inline const computed::GridPosition &
      GridItemStart(GridTrackSizingDirection direction) const noexcept;

    KRYS_NODISCARD inline const computed::GridPosition &
      GridItemEnd(GridTrackSizingDirection direction) const noexcept;

#pragma endregion

#pragma region Colours

    /// @brief The colour of the colour property @p colorProperty, with `currentcolor` resolved. The colour of
    /// `text-decoration-color: currentcolor` is that of a visible stroke, when the text has one.
    KRYS_NODISCARD Colour ColorResolvingCurrentColor(PropertyId colorProperty) const noexcept;

    /// @brief @p color with `currentcolor` resolved to this style's `color`.
    KRYS_NODISCARD Colour ColorResolvingCurrentColor(const computed::Color &color) const noexcept;

#pragma endregion

#pragma region Line height

    /// @brief The used line height, in pixels.
    KRYS_NODISCARD float ComputedLineHeight() const noexcept;

    /// @brief The line height @p lineHeight gives with this style's font, in pixels.
    KRYS_NODISCARD float ComputeLineHeight(const computed::LineHeight &lineHeight) const noexcept;

#pragma endregion

    /// @brief The used `z-index` a style starts with.
    KRYS_NODISCARD constexpr static computed::ZIndex InitialUsedZIndex() noexcept;

  private:
    // Replaces @p a's data with @p b's, for `Replace`.
    ComputedStyle(ComputedStyle &a, ComputedStyle &&b) noexcept;

    KRYS_NODISCARD const computed::Color &UnresolvedColorForProperty(PropertyId colorProperty) const noexcept;
  };
}
