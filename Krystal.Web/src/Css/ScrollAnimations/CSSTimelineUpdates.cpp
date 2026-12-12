/*
 * Copyright (C) 2021 Apple Inc. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/ScrollAnimations/CSSTimelineUpdates.hpp"
#include "Krystal.Web/Animation/Timelines/ViewTimeline.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Css/Resolution/Styleable.hpp"
#include "Krystal.Web/Css/ScrollAnimations/StyleOriginatedTimelinesController.hpp"

namespace krys::web::css
{
  void UpdateCSSScrollTimelines(const Styleable &styleable, const ComputedStyle *currentStyle,
                                const ComputedStyle &afterChangeStyle) noexcept
  {
    auto updateAnonymousScrollTimelines = [&]
    {
      if (currentStyle && currentStyle->GetScrollTimelines() == afterChangeStyle.GetScrollTimelines())
      {
        return;
      }

      const auto &currentTimelines = afterChangeStyle.GetScrollTimelines();
      for (const auto &currentTimeline : currentTimelines)
      {
        currentTimeline->SetSource(&styleable.Element);
      }

      if (!currentStyle)
      {
        return;
      }

      for (const auto &previousTimeline : currentStyle->GetScrollTimelines())
      {
        if (!std::ranges::contains(currentTimelines, previousTimeline)
            && previousTimeline->SourceIgnoringPendingStyle().get() == &styleable.Element)
        {
          previousTimeline->SetSource(nullptr);
        }
      }
    };

    auto updateNamedScrollTimelines = [&]
    {
      if (currentStyle && currentStyle->ScrollTimelineNames() == afterChangeStyle.ScrollTimelineNames()
          && currentStyle->ScrollTimelineAxes() == afterChangeStyle.ScrollTimelineAxes())
      {
        return;
      }

      auto &styleOriginatedTimelinesController =
        styleable.Element.NodeDocument().EnsureStyleOriginatedTimelinesController();

      const auto &currentTimelineNames = afterChangeStyle.ScrollTimelineNames();
      const auto &currentTimelineAxes = afterChangeStyle.ScrollTimelineAxes();
      auto numberOfAxes = currentTimelineAxes.size();
      for (size_t i = 0; i < currentTimelineNames.size(); ++i)
      {
        styleOriginatedTimelinesController.RegisterNamedScrollTimeline(
          currentTimelineNames[i].Value.Value, styleable, currentTimelineAxes[i % numberOfAxes]);
      }

      if (!currentStyle)
      {
        return;
      }

      for (const auto &previousTimelineName : currentStyle->ScrollTimelineNames())
      {
        if (!std::ranges::contains(currentTimelineNames, previousTimelineName))
        {
          styleOriginatedTimelinesController.UnregisterNamedTimeline(previousTimelineName.Value.Value,
                                                                     styleable);
        }
      }
    };

    updateAnonymousScrollTimelines();
    updateNamedScrollTimelines();
  }

  void UpdateCSSViewTimelines(const Styleable &styleable, const ComputedStyle *currentStyle,
                              const ComputedStyle &afterChangeStyle) noexcept
  {
    auto updateAnonymousViewTimelines = [&]
    {
      if (currentStyle && currentStyle->GetViewTimelines() == afterChangeStyle.GetViewTimelines())
      {
        return;
      }

      const auto &currentTimelines = afterChangeStyle.GetViewTimelines();
      for (const auto &currentTimeline : currentTimelines)
      {
        currentTimeline->SetSubject(&styleable.Element);
      }

      if (!currentStyle)
      {
        return;
      }

      for (const auto &previousTimeline : currentStyle->GetViewTimelines())
      {
        if (!std::ranges::contains(currentTimelines, previousTimeline)
            && previousTimeline->Subject() == &styleable.Element)
        {
          previousTimeline->SetSubject(nullptr);
        }
      }
    };

    auto updateNamedViewTimelines = [&]
    {
      if ((currentStyle && currentStyle->ViewTimelineNames() == afterChangeStyle.ViewTimelineNames())
          && (currentStyle && currentStyle->ViewTimelineAxes() == afterChangeStyle.ViewTimelineAxes())
          && (currentStyle && currentStyle->ViewTimelineInsets() == afterChangeStyle.ViewTimelineInsets()))
      {
        return;
      }

      auto &styleOriginatedTimelinesController =
        styleable.Element.NodeDocument().EnsureStyleOriginatedTimelinesController();

      const auto &currentTimelineNames = afterChangeStyle.ViewTimelineNames();
      const auto &currentTimelineAxes = afterChangeStyle.ViewTimelineAxes();
      const auto &currentTimelineInsets = afterChangeStyle.ViewTimelineInsets();
      auto numberOfAxes = currentTimelineAxes.size();
      auto numberOfInsets = currentTimelineInsets.size();
      for (size_t i = 0; i < currentTimelineNames.size(); ++i)
      {
        styleOriginatedTimelinesController.RegisterNamedViewTimeline(
          currentTimelineNames[i].Value.Value, styleable, currentTimelineAxes[i % numberOfAxes],
          currentTimelineInsets[i % numberOfInsets]);
      }

      if (!currentStyle)
      {
        return;
      }

      for (const auto &previousTimelineName : currentStyle->ViewTimelineNames())
      {
        if (!std::ranges::contains(currentTimelineNames, previousTimelineName))
        {
          styleOriginatedTimelinesController.UnregisterNamedTimeline(previousTimelineName.Value.Value,
                                                                     styleable);
        }
      }
    };

    updateAnonymousViewTimelines();
    updateNamedViewTimelines();
  }
}
