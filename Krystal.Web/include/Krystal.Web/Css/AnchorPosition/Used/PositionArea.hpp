#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Web/Css/Align/Used/SelfPosition.hpp"
#include "Krystal.Web/Css/AnchorPosition/Computed/PositionAreaTrack.hpp"
#include "Krystal.Web/Graphics/Geometry/BoxSides.hpp"
#include "Krystal.Web/Text/WritingMode.hpp"

namespace krys::web::css::used
{
  /// @brief What a `position-area` is resolved in: the writing modes its logical keywords refer to, the
  /// containing block's and, for the self- ones, the box's own.
  struct PositionAreaContext
  {
    WritingMode ContainerWritingMode;
    WritingMode SelfWritingMode;
  };

  /// @brief A `position-area` resolved for layout. In each physical axis, it has the track of the
  /// position-area grid that the box is put in, in the direction the container's coordinates increase, and
  /// what `normal` self-alignment behaves as there: towards the anchor, or centred on it.
  // https://drafts.csswg.org/css-anchor-position-1/#position-area-grid-resolution
  // https://drafts.csswg.org/css-anchor-position-1/#position-area-alignment
  class PositionArea
  {
  private:
    computed::PositionAreaTrack _horizontalTrack {computed::PositionAreaTrack::SpanAll};
    computed::PositionAreaTrack _verticalTrack {computed::PositionAreaTrack::SpanAll};
    SelfPosition _horizontalAlignment {SelfPosition::AnchorCenter};
    SelfPosition _verticalAlignment {SelfPosition::AnchorCenter};

  public:
    constexpr PositionArea(computed::PositionAreaTrack horizontalTrack,
                           computed::PositionAreaTrack verticalTrack, SelfPosition horizontalAlignment,
                           SelfPosition verticalAlignment) noexcept
        : _horizontalTrack(horizontalTrack), _verticalTrack(verticalTrack),
          _horizontalAlignment(horizontalAlignment), _verticalAlignment(verticalAlignment)
    {
    }

    /// @brief The track in @p axis, its start and end those of the container's coordinates.
    KRYS_NODISCARD constexpr computed::PositionAreaTrack Track(BoxAxis axis) const noexcept
    {
      return BoxAxis::Horizontal == axis ? _horizontalTrack : _verticalTrack;
    }

    /// @brief What `normal` self-alignment behaves as in @p axis.
    KRYS_NODISCARD constexpr SelfPosition DefaultAlignment(BoxAxis axis) const noexcept
    {
      return BoxAxis::Horizontal == axis ? _horizontalAlignment : _verticalAlignment;
    }

    KRYS_NODISCARD constexpr bool operator==(const PositionArea &) const noexcept = default;
  };
}
