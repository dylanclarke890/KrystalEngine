#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Block/BoxSizing.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutUnit.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

#include <algorithm>

namespace krys::web::layout
{
  /// @brief A replaced box's natural size on the axes of @p writingMode, or its default size where it has
  /// none.
  KRYS_NODISCARD LayoutSize ReplacedNaturalSize(const ElementBox &box, WritingMode writingMode) noexcept;

  /// @brief A replaced box's natural inline size over its block size on the axes of @p writingMode; null if
  /// it has no natural ratio.
  KRYS_NODISCARD Maybe<double> ReplacedNaturalRatio(const ElementBox &box, WritingMode writingMode) noexcept;

  /// @brief What the sizes in a replaced box's style are of, each if that's definite.
  struct ReplacedSizeBasis
  {
    /// @brief What percentages of its width are of, and of its height, and of its minimum and maximum
    /// heights.
    Maybe<LayoutUnit> Width;
    Maybe<LayoutUnit> Height;
    Maybe<LayoutUnit> HeightLimits;

    /// @brief How wide and how high its border box is if it fills its containing block, as `stretch` makes
    /// it.
    Maybe<LayoutUnit> StretchedWidth;
    Maybe<LayoutUnit> StretchedHeight;
  };

  /// @brief Sizes a replaced box's content: its specified width and height, with an auto one from the other
  /// by its ratio, or else its natural size, each then clamped by its min and max. With both auto, its
  /// natural width and height are first clamped by the min and max sizes the other axis transfers through
  /// the ratio, each axis on its own, so the ratio may not survive. One with a natural ratio but no natural
  /// width or height is as wide as its containing block lets it be.
  /// @see https://www.w3.org/TR/CSS2/visudet.html#inline-replaced-width
  /// @see https://www.w3.org/TR/CSS2/visudet.html#inline-replaced-height
  /// @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio-size-transfers
  class ReplacedBoxSizer
  {
  private:
    struct Limits
    {
      Maybe<LayoutUnit> MinWidth;
      Maybe<LayoutUnit> MaxWidth;
      Maybe<LayoutUnit> MinHeight;
      Maybe<LayoutUnit> MaxHeight;
    };

    const css::ComputedStyle &_style;
    ReplacedSizeBasis _basis;
    LayoutUnit _horizontalBorderAndPadding;
    LayoutUnit _verticalBorderAndPadding;

    /// @brief Its natural size along its own axes, and whether it has each of them itself.
    LayoutSize _naturalSize;
    bool _hasNaturalWidth;
    bool _hasNaturalHeight;

    /// @brief Its width over its height, or 0 if it has no ratio, and whether that's of its border box.
    float _ratio {0};
    bool _isRatioOfBorderBox {false};

    /// @brief Whether it's a missing image with a ratio of its own.
    bool _hasMissingImageRatio;

  public:
    ReplacedBoxSizer(const ElementBox &box, const ReplacedSizeBasis &basis, const BlockLayoutBoxEdges &edges,
                     const MissingImageContent *missingImage) noexcept
        : _style(box.Style()), _basis(basis), _horizontalBorderAndPadding(edges.HorizontalBorderAndPadding()),
          _verticalBorderAndPadding(edges.VerticalBorderAndPadding()),
          _naturalSize(ReplacedNaturalSize(box, _style.GetWritingMode())),
          _hasNaturalWidth(_style.GetWritingMode().IsVertical() ? box.HasNaturalHeight()
                                                                : box.HasNaturalWidth()),
          _hasNaturalHeight(_style.GetWritingMode().IsVertical() ? box.HasNaturalWidth()
                                                                 : box.HasNaturalHeight()),
          _hasMissingImageRatio(missingImage && missingImage->Ratio)
    {
      // Its ratio is its natural size's, unless it's a missing image with one of its own; `aspect-ratio`
      // gives it one in place of its natural one, or with `auto`, only if it has none, and then its natural
      // height comes from its natural width. A box with size containment has none (a natural ratio of 0).
      // @see https://drafts.csswg.org/css-sizing-4/#aspect-ratio
      _ratio = _hasMissingImageRatio
                 ? *missingImage->Ratio
                 : static_cast<float>(ReplacedNaturalRatio(box, _style.GetWritingMode()).value_or(0));
      const auto &aspectRatio = _style.AspectRatio();
      if (!aspectRatio.IsRatio() && !(aspectRatio.IsAutoAndRatio() && _ratio <= 0))
      {
        return;
      }
      _ratio = static_cast<float>(_style.LogicalAspectRatio());
      _isRatioOfBorderBox = _style.BoxSizingForAspectRatio() == css::computed::BoxSizing::BorderBox;
      if (HasRatio() && !_hasMissingImageRatio)
      {
        _naturalSize = _hasNaturalWidth || !_hasNaturalHeight
                         ? LayoutSize(_naturalSize.Width(), HeightForWidth(_naturalSize.Width()))
                         : LayoutSize(WidthForHeight(_naturalSize.Height()), _naturalSize.Height());
      }
    }

    /// @brief Its width over its height, if it has a ratio other than a missing image's own.
    KRYS_NODISCARD Maybe<double> Ratio() const noexcept
    {
      return HasRatio() && !_hasMissingImageRatio ? Maybe<double>(_ratio) : null;
    }

    KRYS_NODISCARD bool IsRatioOfBorderBox() const noexcept
    {
      return _isRatioOfBorderBox;
    }

    /// @brief Its content's size. A width or height it's given, as a flex item's, is its used one.
    KRYS_NODISCARD LayoutSize UsedSize(Maybe<LayoutUnit> givenWidth = null,
                                       Maybe<LayoutUnit> givenHeight = null) const noexcept
    {
      auto width = givenWidth ? givenWidth : WidthFromStyle(_style.LogicalWidth());
      auto height = givenHeight ? givenHeight : HeightFromStyle(_style.LogicalHeight(), _basis.Height);
      auto limits = givenWidth ? Limits {} : WidthLimits();
      if (!givenHeight)
      {
        AddHeightLimits(limits, width);
      }
      if (!givenWidth)
      {
        auto minIsContent = BlockLayoutIsContentSize(_style.LogicalMinWidth());
        auto maxIsContent = BlockLayoutIsContentSize(_style.LogicalMaxWidth());
        if (minIsContent || maxIsContent)
        {
          auto contentWidth = SizeWith(null, height, WithoutWidthLimits(limits)).Width();
          limits.MinWidth = minIsContent ? Maybe<LayoutUnit>(contentWidth) : limits.MinWidth;
          limits.MaxWidth = maxIsContent ? Maybe<LayoutUnit>(contentWidth) : limits.MaxWidth;
        }
      }
      return SizeWith(width, height, limits);
    }

    /// @brief How wide it is with an auto width that nothing limits, which is what `min-content`,
    /// `max-content` and `fit-content` make it, at the height it's given or its style's.
    KRYS_NODISCARD LayoutUnit ContentWidth(Maybe<LayoutUnit> givenHeight = null) const noexcept
    {
      auto height = givenHeight ? givenHeight : HeightFromStyle(_style.LogicalHeight(), _basis.Height);
      auto limits = Limits {};
      if (!givenHeight)
      {
        AddHeightLimits(limits, null);
      }
      return SizeWith(null, height, limits).Width();
    }

    /// @brief How high it is with an auto height that nothing limits, at the width it's given or its
    /// style's.
    KRYS_NODISCARD LayoutUnit ContentHeight(Maybe<LayoutUnit> givenWidth = null) const noexcept
    {
      return SizeWith(givenWidth ? givenWidth : WidthFromStyle(_style.LogicalWidth()), null,
                      givenWidth ? Limits {} : WidthLimits())
        .Height();
    }

  private:
    KRYS_NODISCARD static Limits WithoutWidthLimits(Limits limits) noexcept
    {
      limits.MinWidth = limits.MaxWidth = null;
      return limits;
    }

    KRYS_NODISCARD bool HasRatio() const noexcept
    {
      return _ratio > 0;
    }

    KRYS_NODISCARD LayoutUnit WidthForHeight(LayoutUnit height) const noexcept
    {
      return _isRatioOfBorderBox
               ? std::max(0_lu, LayoutUnit((height + _verticalBorderAndPadding).ToFloat() * _ratio)
                                  - _horizontalBorderAndPadding)
               : LayoutUnit(height.ToFloat() * _ratio);
    }

    KRYS_NODISCARD LayoutUnit HeightForWidth(LayoutUnit width) const noexcept
    {
      return _isRatioOfBorderBox
               ? std::max(0_lu, LayoutUnit((width + _horizontalBorderAndPadding).ToFloat() / _ratio)
                                  - _verticalBorderAndPadding)
               : LayoutUnit(width.ToFloat() / _ratio);
    }

    /// @brief The content width a size in its style gives; null if it's auto, or acts as that.
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit> WidthFromStyle(const TSize &size) const noexcept
    {
      if (size.IsFillAvailable())
      {
        return BlockLayoutNonNegative(Less(_basis.StretchedWidth, _horizontalBorderAndPadding));
      }
      return BlockLayoutContentSize(size, _basis.Width, _horizontalBorderAndPadding, _style);
    }

    /// @brief The same for a height, percentages being of @p basis.
    template <typename TSize>
    KRYS_NODISCARD Maybe<LayoutUnit> HeightFromStyle(const TSize &size,
                                                     Maybe<LayoutUnit> basis) const noexcept
    {
      if (size.IsFillAvailable())
      {
        return BlockLayoutNonNegative(Less(_basis.StretchedHeight, _verticalBorderAndPadding));
      }
      return BlockLayoutContentSize(size, basis, _verticalBorderAndPadding, _style);
    }

    KRYS_NODISCARD static Maybe<LayoutUnit> Less(Maybe<LayoutUnit> size, LayoutUnit part) noexcept
    {
      return size ? Maybe<LayoutUnit>(*size - part) : null;
    }

    /// @brief The limits its style puts on its width, but for its content's.
    KRYS_NODISCARD Limits WidthLimits() const noexcept
    {
      auto limits = Limits {};
      limits.MinWidth = WidthFromStyle(_style.LogicalMinWidth());
      limits.MaxWidth = WidthFromStyle(_style.LogicalMaxWidth());
      return limits;
    }

    /// @brief Adds those on its height to @p limits: its content's is the one its width, @p width, gives.
    void AddHeightLimits(Limits &limits, Maybe<LayoutUnit> width) const noexcept
    {
      auto limit = [&](const auto &size)
      {
        return BlockLayoutIsContentSize(size)
                 ? Maybe<LayoutUnit>(SizeWith(width, null, WithoutHeightLimits(limits)).Height())
                 : HeightFromStyle(size, _basis.HeightLimits);
      };
      auto minimum = limit(_style.LogicalMinHeight());
      limits.MaxHeight = limit(_style.LogicalMaxHeight());
      limits.MinHeight = minimum;
    }

    KRYS_NODISCARD static Limits WithoutHeightLimits(Limits limits) noexcept
    {
      limits.MinHeight = limits.MaxHeight = null;
      return limits;
    }

    /// @brief Its content's size with a width of @p width and a height of @p height, each auto if it's
    /// null, within @p limits.
    KRYS_NODISCARD LayoutSize SizeWith(Maybe<LayoutUnit> width, Maybe<LayoutUnit> height,
                                       const Limits &limits) const noexcept
    {
      const auto &[minWidth, maxWidth, minHeight, maxHeight] = limits;
      if (!width && !height && _naturalSize.Width() > 0 && _naturalSize.Height() > 0
          && !_hasMissingImageRatio)
      {
        // The min and max of one axis, carried to the other by the ratio; a max never below its min.
        auto transfer = [&](Maybe<LayoutUnit> minimum, Maybe<LayoutUnit> maximum, bool toWidth)
        {
          auto throughRatio = [&](LayoutUnit size)
          {
            return toWidth ? WidthForHeight(size) : HeightForWidth(size);
          };
          auto transferredMin = HasRatio() && minimum && *minimum > 0 ? throughRatio(*minimum) : 0_lu;
          auto transferredMax =
            HasRatio() && maximum ? std::max(transferredMin, throughRatio(*maximum)) : LayoutUnit::Max();
          return Pair<LayoutUnit, LayoutUnit> {transferredMin, transferredMax};
        };
        auto [widthMin, widthMax] = transfer(minHeight, maxHeight, true);
        auto [heightMin, heightMax] = transfer(minWidth, maxWidth, false);
        if (HasRatio() && (!_hasNaturalWidth || !_hasNaturalHeight))
        {
          auto usedWidth = _naturalSize.Width();
          if (!_hasNaturalWidth && _hasNaturalHeight)
          {
            usedWidth = WidthForHeight(BlockLayoutClamp(_naturalSize.Height(), minHeight, maxHeight));
          }
          else if (!_hasNaturalWidth && _basis.StretchedWidth)
          {
            usedWidth = std::max(0_lu, *_basis.StretchedWidth - _horizontalBorderAndPadding);
          }
          else if (!_hasNaturalWidth && !_style.LogicalWidth().IsPercentOrCalculated())
          {
            usedWidth = 0_lu;
          }
          usedWidth = BlockLayoutClamp(std::clamp(usedWidth, widthMin, widthMax), minWidth, maxWidth);
          auto usedHeight = _hasNaturalHeight ? std::clamp(_naturalSize.Height(), heightMin, heightMax)
                                              : HeightForWidth(usedWidth);
          return {usedWidth, BlockLayoutClamp(usedHeight, minHeight, maxHeight)};
        }
        return {
          BlockLayoutClamp(std::clamp(_naturalSize.Width(), widthMin, widthMax), minWidth, maxWidth),
          BlockLayoutClamp(std::clamp(_naturalSize.Height(), heightMin, heightMax), minHeight, maxHeight)};
      }
      if (height)
      {
        height = BlockLayoutClamp(*height, minHeight, maxHeight);
      }
      auto usedWidth = BlockLayoutClamp(width                  ? *width
                                        : height && HasRatio() ? WidthForHeight(*height)
                                                               : _naturalSize.Width(),
                                        minWidth, maxWidth);
      // A missing image's own ratio applies only to a width it doesn't take from its size.
      auto ratioApplies = HasRatio() && !(_hasMissingImageRatio && usedWidth == _naturalSize.Width());
      return {usedWidth,
              height ? *height
                     : BlockLayoutClamp(ratioApplies ? HeightForWidth(usedWidth) : _naturalSize.Height(),
                                        minHeight, maxHeight)};
    }
  };
}
