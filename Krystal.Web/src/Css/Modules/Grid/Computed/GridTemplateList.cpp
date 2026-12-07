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

#include "Krystal.Web/Css/Modules/Grid/Computed/GridTemplateList.hpp"

#include "Krystal.Maths/Extras.hpp"
#include "Krystal.Web/Css/Modules/Cascade/Builder/BuilderState.hpp"
#include "Krystal.Web/Css/Modules/Grid/Computed/GridPosition.hpp"
#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateList.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesConversions.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/SpecifiedFrom.hpp"
#include "Krystal.Web/Css/Values/ValueList.hpp"
#include "Krystal.Web/Style/Builder/BuilderChecking.hpp"

namespace krys::web::css::computed
{
  GridTemplateList::GridTemplateList(GridTrackList &&entries) noexcept : Tracks {krys::move(entries)}
  {
    if (Tracks.empty())
    {
      return;
    }

    auto createGridLineNamesList = [](const auto &names, uint32 currentNamedGridLine,
                                      GridNamedLinesMap &namedGridLines,
                                      GridOrderedNamedLinesMap &orderedNamedGridLines)
    {
      auto &orderedResult = orderedNamedGridLines.Map.try_emplace(currentNamedGridLine).first->second;
      for (const auto &name : names)
      {
        namedGridLines.Map.try_emplace(name).first->second.push_back(currentNamedGridLine);
        orderedResult.push_back(name);
      }
    };

    uint32 currentNamedGridLine = 0;
    uint32 autoRepeatIndex = 0;
    for (const auto &entry : Tracks)
    {
      krys::SwitchOn(
        entry,
        [&](const GridTrackSize &size)
        {
          ++currentNamedGridLine;
          Sizes.push_back(size);
        },
        [&](const List<CSSOMString> &names)
        {
          createGridLineNamesList(names, currentNamedGridLine, NamedLines, OrderedNamedLines);
          // Subgrids only have line names defined, not track sizes, so we want our count
          // to be the number of lines named rather than number of sized tracks.
          if (Subgrid)
          {
            ++currentNamedGridLine;
          }
        },
        [&](const GridTrackEntryRepeat &repeat)
        {
          for (size_t i = 0; i < repeat.Repeats; ++i)
          {
            for (const auto &repeatEntry : repeat.Tracks)
            {
              if (const auto *names = std::get_if<List<CSSOMString>>(&repeatEntry))
              {
                createGridLineNamesList(*names, currentNamedGridLine, NamedLines, OrderedNamedLines);
                // Subgrids only have line names defined, not track sizes, so we want our count
                // to be the number of lines named rather than number of sized tracks.
                if (Subgrid)
                {
                  ++currentNamedGridLine;
                }
              }
              else
              {
                ++currentNamedGridLine;
                Sizes.push_back(std::get<GridTrackSize>(repeatEntry));
              }
            }
          }
        },
        [&](const GridTrackEntryAutoRepeat &repeat)
        {
          krys_debug_assert(!autoRepeatIndex);
          autoRepeatIndex = 0;
          AutoRepeatType = repeat.Type;
          for (const auto &autoRepeatEntry : repeat.Tracks)
          {
            if (const auto *names = std::get_if<List<CSSOMString>>(&autoRepeatEntry))
            {
              createGridLineNamesList(*names, autoRepeatIndex, AutoRepeatNamedLines,
                                      AutoRepeatOrderedNamedLines);
              if (Subgrid)
              {
                ++autoRepeatIndex;
              }
              continue;
            }
            ++autoRepeatIndex;
            AutoRepeatSizes.push_back(std::get<GridTrackSize>(autoRepeatEntry));
          }
          AutoRepeatInsertionPoint = currentNamedGridLine;
          if (!Subgrid)
          {
            ++currentNamedGridLine;
          }
        },
        [&](const GridTrackEntrySubgrid &) { Subgrid = true; });
    }

    // The parser should have rejected any <track-list> without any <track-size> as
    // this is not conformant to the syntax.
    krys_debug_assert(!Sizes.empty() || !AutoRepeatSizes.empty() || Subgrid);
  }
}

namespace krys::web::style
{
  // MARK: - Conversion
  css::computed::GridTemplateList
    CSSValueConversion<css::computed::GridTemplateList>::operator()(BuilderState &state,
                                                                    const css::Value &value) noexcept
  {
    using css::computed::GridTrackList;
    auto specified = css::SpecifiedFrom<css::specified::GridTemplateList>(value);
    if (!specified)
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::None {};
    }

    auto toNames = [](const css::specified::GridLineNames &lineNames)
    {
      return List<CSSOMString>(
        std::from_range,
        lineNames.Names
          | std::views::transform([](const css::CustomIdentifier &name) { return name.Value.ToString(); }));
    };

    auto toTrackList = [&](const css::specified::GridTrackList &items, bool isSubgrid) -> GridTrackList
    {
      // https://drafts.csswg.org/css-grid-2/#computed-tracks
      // The computed track list of a non-subgrid axis is a list alternating between line name sets
      // and track sections, with the first and last items being line name sets.
      auto ensureLineNames = [&](auto &list)
      {
        if (isSubgrid)
        {
          return;
        }
        if (list.empty() || !std::holds_alternative<List<CSSOMString>>(list.back()))
        {
          list.emplace_back(List<CSSOMString> {});
        }
      };

      auto toRepeatList = [&](const css::SpaceSeparatedList<css::specified::GridRepeatItem> &repeated)
      {
        css::computed::RepeatTrackList repeatList;
        for (const auto &item : repeated)
        {
          krys::SwitchOn(
            item,
            [&](const css::specified::GridLineNames &names) { repeatList.emplace_back(toNames(names)); },
            [&](const css::specified::GridTrackSize &size)
            {
              ensureLineNames(repeatList);
              repeatList.emplace_back(ConvertToStyle(size, state));
            });
        }
        ensureLineNames(repeatList);
        return repeatList;
      };

      GridTrackList trackList;
      if (isSubgrid)
      {
        trackList.emplace_back(css::computed::GridTrackEntrySubgrid {});
      }
      for (const auto &item : items)
      {
        krys::SwitchOn(
          item, [&](const css::specified::GridLineNames &names) { trackList.emplace_back(toNames(names)); },
          [&](const css::specified::GridTrackSize &size)
          {
            ensureLineNames(trackList);
            trackList.emplace_back(ConvertToStyle(size, state));
          },
          [&](const css::specified::GridRepeatFunction &repeat)
          {
            ensureLineNames(trackList);
            auto tracks = toRepeatList(get<1>(repeat.Parameters));
            krys::SwitchOn(
              get<0>(repeat.Parameters),
              [&](css::keywords::AutoFill)
              {
                trackList.emplace_back(css::computed::GridTrackEntryAutoRepeat {
                  .Type = AutoRepeatType::Fill, .Tracks = krys::move(tracks)});
              },
              [&](css::keywords::AutoFit)
              {
                trackList.emplace_back(css::computed::GridTrackEntryAutoRepeat {
                  .Type = AutoRepeatType::Fit, .Tracks = krys::move(tracks)});
              },
              [&](const auto &count)
              {
                auto repetitions =
                  std::clamp<uint32>(ConvertToStyle(count, state).Value, 1u,
                                     static_cast<uint32>(css::computed::GridPosition::Max()));
                trackList.emplace_back(
                  css::computed::GridTrackEntryRepeat {.Repeats = repetitions, .Tracks = krys::move(tracks)});
              });
          });
      }
      ensureLineNames(trackList);
      return trackList;
    };

    return krys::SwitchOn(
      *specified, [](css::keywords::None keyword) -> css::computed::GridTemplateList { return keyword; },
      [&](css::keywords::Subgrid) -> css::computed::GridTemplateList { return {toTrackList({}, true)}; },
      [&](const css::specified::GridSubgrid &subgrid) -> css::computed::GridTemplateList
      { return {toTrackList(get<1>(subgrid), true)}; },
      [&](const css::specified::GridTrackList &tracks) -> css::computed::GridTemplateList
      { return {toTrackList(tracks, false)}; });
  }

  // MARK: - Blending
  KRYS_NODISCARD static css::computed::RepeatTrackList
    BlendRepeatList(const css::computed::RepeatTrackList &from, const css::computed::RepeatTrackList &to,
                    const BlendingContext &context) noexcept
  {
    css::computed::RepeatTrackList result;

    for (size_t i = 0; i < from.size(); ++i)
    {
      krys::SwitchOn(
        from[i], [&](const css::computed::GridTrackSize &size)
        { result.emplace_back(style::Blend(size, std::get<css::computed::GridTrackSize>(to[i]), context)); },
        [&](const List<CSSOMString> &names)
        {
          if (context.Progress < 0.5)
          {
            result.emplace_back(names);
          }
          else
          {
            result.emplace_back(std::get<List<CSSOMString>>(to[i]));
          }
        });
    }

    return result;
  }

  bool Blending<css::computed::GridTemplateList>::CanBlend(const css::computed::GridTemplateList &from,
                                                           const css::computed::GridTemplateList &to) noexcept
  {
    if (from.Tracks.size() != to.Tracks.size())
    {
      return false;
    }

    for (size_t i = 0; i < from.Tracks.size(); ++i)
    {
      const auto &toEntry = to.Tracks[i];
      bool canBlend = krys::SwitchOn(
        from.Tracks[i], [&](const css::computed::GridTrackSize &)
        { return std::holds_alternative<css::computed::GridTrackSize>(toEntry); },
        [&](const List<CSSOMString> &) { return std::holds_alternative<List<CSSOMString>>(toEntry); },
        [&](const css::computed::GridTrackEntryRepeat &repeat)
        {
          const auto *toRepeat = std::get_if<css::computed::GridTrackEntryRepeat>(&toEntry);
          return toRepeat && repeat.Repeats == toRepeat->Repeats
                 && repeat.Tracks.size() == toRepeat->Tracks.size();
        },
        [](const css::computed::GridTrackEntryAutoRepeat &) { return false; },
        [](const css::computed::GridTrackEntrySubgrid &) { return false; });
      if (!canBlend)
      {
        return false;
      }
    }

    return true;
  }

  css::computed::GridTemplateList
    Blending<css::computed::GridTemplateList>::Blend(const css::computed::GridTemplateList &from,
                                                     const css::computed::GridTemplateList &to,
                                                     const BlendingContext &context) noexcept
  {
    if (!CanBlend(from, to))
    {
      return context.Progress < 0.5 ? from : to;
    }

    css::computed::GridTrackList result;

    for (size_t i = 0; i < from.Tracks.size(); ++i)
    {
      const auto &toEntry = to.Tracks[i];
      krys::SwitchOn(
        from.Tracks[i],
        [&](const css::computed::GridTrackSize &size)
        {
          result.emplace_back(style::Blend(size, std::get<css::computed::GridTrackSize>(toEntry), context));
        },
        [&](const List<CSSOMString> &names)
        {
          if (context.Progress < 0.5)
          {
            result.emplace_back(names);
          }
          else
          {
            result.emplace_back(std::get<List<CSSOMString>>(toEntry));
          }
        },
        [&](const css::computed::GridTrackEntryRepeat &repeatFrom)
        {
          const auto &repeatTo = std::get<css::computed::GridTrackEntryRepeat>(toEntry);
          css::computed::GridTrackEntryRepeat repeatResult;
          repeatResult.Repeats = repeatFrom.Repeats;
          repeatResult.Tracks = BlendRepeatList(repeatFrom.Tracks, repeatTo.Tracks, context);
          result.emplace_back(krys::move(repeatResult));
        },
        [&](const css::computed::GridTrackEntryAutoRepeat &repeatFrom)
        {
          const auto &repeatTo = std::get<css::computed::GridTrackEntryAutoRepeat>(toEntry);
          css::computed::GridTrackEntryAutoRepeat repeatResult;
          repeatResult.Type = repeatFrom.Type;
          repeatResult.Tracks = BlendRepeatList(repeatFrom.Tracks, repeatTo.Tracks, context);
          result.emplace_back(krys::move(repeatResult));
        },
        [](const css::computed::GridTrackEntrySubgrid &) {});
    }

    return css::computed::GridTemplateList {krys::move(result)};
  }
}
