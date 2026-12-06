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
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesBlending.hpp"
#include "Krystal.Web/Css/Modules/Values/Computed/NumericTypesCSSValueConversion.hpp"
#include "Krystal.Web/Css/Values/GridAutoRepeatValue.hpp"
#include "Krystal.Web/Css/Values/GridIntegerRepeatValue.hpp"
#include "Krystal.Web/Css/Values/GridLineNamesValue.hpp"
#include "Krystal.Web/Css/Values/SubgridValue.hpp"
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
    const css::ValueContainingList *valueList = nullptr;
    css::computed::GridTrackList trackList;

    const auto *subgridValue = DynamicDowncast<css::SubgridValue>(value);
    if (const auto *primitiveValue = DynamicDowncast<css::PrimitiveValue>(value))
    {
      if (primitiveValue->ValueId() == css::ValueId::None)
      {
        return css::keywords::None {};
      }
    }
    else if (subgridValue)
    {
      valueList = subgridValue;
      trackList.emplace_back(css::computed::GridTrackEntrySubgrid {});
    }
    else if (const auto *list = DynamicDowncast<css::ValueList>(value))
    {
      valueList = list;
    }
    else
    {
      state.SetCurrentPropertyInvalidAtComputedValueTime();
      return css::keywords::None {};
    }

    // https://drafts.csswg.org/css-grid-2/#computed-tracks
    // The computed track list of a non-subgrid axis is a list alternating between line name sets
    // and track sections, with the first and last items being line name sets.
    auto ensureLineNames = [&](auto &list)
    {
      if (subgridValue)
      {
        return;
      }
      if (list.empty() || !std::holds_alternative<List<CSSOMString>>(list.back()))
      {
        list.emplace_back(List<CSSOMString> {});
      }
    };

    auto buildRepeatList = [&](const css::Value &repeatValue, css::computed::RepeatTrackList &repeatList)
    {
      const auto *vectorValue = RequiredDowncast<css::ValueContainingList>(state, repeatValue);
      if (!vectorValue)
      {
        return;
      }

      for (const auto &currentValue : *vectorValue)
      {
        if (const auto *namesValue = DynamicDowncast<css::GridLineNamesValue>(currentValue))
        {
          auto names = namesValue->Names();
          repeatList.emplace_back(List<CSSOMString>(names.begin(), names.end()));
        }
        else
        {
          ensureLineNames(repeatList);
          repeatList.emplace_back(ConvertCSSValueToStyle<css::computed::GridTrackSize>(state, currentValue));
        }
      }

      if (!repeatList.empty())
      {
        ensureLineNames(repeatList);
      }
    };

    auto addOne = [&](const css::Value &currentValue)
    {
      if (const auto *namesValue = DynamicDowncast<css::GridLineNamesValue>(currentValue))
      {
        auto names = namesValue->Names();
        trackList.emplace_back(List<CSSOMString>(names.begin(), names.end()));
        return;
      }

      ensureLineNames(trackList);

      if (const auto *autoRepeatValue = DynamicDowncast<css::GridAutoRepeatValue>(currentValue))
      {
        auto autoRepeatId = autoRepeatValue->AutoRepeatID();
        krys_debug_assert(autoRepeatId == css::ValueId::AutoFill || autoRepeatId == css::ValueId::AutoFit);

        css::computed::GridTrackEntryAutoRepeat repeat;
        repeat.Type = autoRepeatId == css::ValueId::AutoFill ? AutoRepeatType::Fill : AutoRepeatType::Fit;
        buildRepeatList(currentValue, repeat.Tracks);
        trackList.emplace_back(krys::move(repeat));
      }
      else if (const auto *integerRepeatValue = DynamicDowncast<css::GridIntegerRepeatValue>(currentValue))
      {
        auto repetitions =
          ClampTo(integerRepeatValue->Repetitions().ResolveAsInteger(state.CssToLengthConversionData()), 1,
                  css::computed::GridPosition::Max());

        css::computed::GridTrackEntryRepeat repeat;
        repeat.Repeats = static_cast<uint32>(repetitions);
        buildRepeatList(currentValue, repeat.Tracks);
        trackList.emplace_back(krys::move(repeat));
      }
      else
      {
        trackList.emplace_back(ConvertCSSValueToStyle<css::computed::GridTrackSize>(state, currentValue));
      }
    };

    if (!valueList)
    {
      addOne(value);
    }
    else
    {
      for (const auto &item : *valueList)
      {
        addOne(item);
      }
    }

    if (!trackList.empty())
    {
      ensureLineNames(trackList);
    }

    return {krys::move(trackList)};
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
