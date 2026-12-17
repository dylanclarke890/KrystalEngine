/*
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridNamedLinesMap.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridOrderedNamedLinesMap.hpp"
#include "Krystal.Web/CSS/Grid/Computed/GridTrackSize.hpp"
#include "Krystal.Web/CSS/Grid/Specified/GridTemplateList.hpp"

namespace krys::web::css::computed
{
  /// @brief The kind of a track list's automatic repetition: `repeat(auto-fill, ...)` or `repeat(auto-fit,
  /// ...)`.
  /// @see https://drafts.csswg.org/css-grid-2/#typedef-auto-repeat
  enum class AutoRepeatType : uint8
  {
    None,
    Fill,
    Fit,
  };

  using RepeatEntry = Variant<GridTrackSize, List<CSSOMString>>;
  using RepeatTrackList = List<RepeatEntry>;

  struct GridTrackEntryRepeat
  {
    uint32 Repeats {0};
    RepeatTrackList Tracks;

    KRYS_NODISCARD bool operator==(const GridTrackEntryRepeat &) const noexcept = default;
  };

  struct GridTrackEntryAutoRepeat
  {
    AutoRepeatType Type {AutoRepeatType::None};
    RepeatTrackList Tracks;

    KRYS_NODISCARD bool operator==(const GridTrackEntryAutoRepeat &) const noexcept = default;
  };

  struct GridTrackEntrySubgrid
  {
    KRYS_NODISCARD bool operator==(const GridTrackEntrySubgrid &) const noexcept = default;
  };

  using GridTrackEntry = Variant<GridTrackSize, List<CSSOMString>, GridTrackEntryRepeat,
                                 GridTrackEntryAutoRepeat, GridTrackEntrySubgrid>;
  using GridTrackList = List<GridTrackEntry>;

  /// @see https://drafts.csswg.org/css-grid-2/#propdef-grid-template-columns
  struct GridTemplateList
  {
    GridTrackList Tracks;

    // Calculated from `Tracks`.

    List<GridTrackSize> Sizes;
    GridNamedLinesMap NamedLines {};
    GridOrderedNamedLinesMap OrderedNamedLines {};

    List<GridTrackSize> AutoRepeatSizes;
    GridNamedLinesMap AutoRepeatNamedLines {};
    GridOrderedNamedLinesMap AutoRepeatOrderedNamedLines {};

    uint32 AutoRepeatInsertionPoint {0};
    css::computed::AutoRepeatType AutoRepeatType {css::computed::AutoRepeatType::None};

    bool Subgrid {false};

    GridTemplateList(keywords::None) noexcept
    {
    }

    GridTemplateList(GridTrackList &&entries) noexcept;

    KRYS_NODISCARD bool IsNone() const noexcept
    {
      return Tracks.empty();
    }

    KRYS_NODISCARD bool operator==(const GridTemplateList &other) const noexcept
    {
      // It is only necessary to compare the `Tracks` member, as the other members
      // are purely cached derived values based on the value of `Tracks`.
      return Tracks == other.Tracks;
    }
  };

  KRYS_NODISCARD inline GridTemplateList InitialGridTemplateColumns() noexcept
  {
    return keywords::None {};
  }

  KRYS_NODISCARD inline GridTemplateList InitialGridTemplateRows() noexcept
  {
    return keywords::None {};
  }
}

namespace krys::web::css::traits
{
  template <>
  struct ToComputed<computed::GridTemplateList>
  {
    KRYS_NODISCARD computed::GridTemplateList operator()(const specified::GridTemplateList &,
                                                         const ComputationContext &) noexcept;
  };

  template <>
  struct Blend<computed::GridTemplateList>
  {
    KRYS_NODISCARD static bool CanBlend(const computed::GridTemplateList &,
                                        const computed::GridTemplateList &) noexcept;

    KRYS_NODISCARD computed::GridTemplateList operator()(const computed::GridTemplateList &,
                                                         const computed::GridTemplateList &,
                                                         const BlendingContext &) noexcept;
  };
}
