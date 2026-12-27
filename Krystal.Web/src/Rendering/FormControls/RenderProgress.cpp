/*
 * Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies).
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public License
 * along with this library; see the file COPYING.LIB.  If not, write to
 * the Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "Krystal.Web/Rendering/FormControls/RenderProgress.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/DOM/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/HTML/Elements/HTMLProgressElement.hpp"
#include "Krystal.Web/Painting/FormControls/RenderTheme.hpp"
#include <cmath>

namespace krys::web
{
  RenderProgress::RenderProgress(HTMLElement &element, css::ComputedStyle &&style) noexcept
      : RenderBlockFlow(Type::Progress, element, krys::move(style)),
        _position(HTMLProgressElement::InvalidPosition),
        _animationTimer(*this, &RenderProgress::AnimationTimerFired)
  {
    krys_debug_assert(IsRenderProgress());
  }

  RenderProgress::~RenderProgress() noexcept = default;

  void RenderProgress::WillBeDestroyed() noexcept
  {
    _animationTimer.Stop();
    RenderBlockFlow::WillBeDestroyed();
  }

  void RenderProgress::UpdateFromElement() noexcept
  {
    auto *element = ProgressElement();
    if (_position == element->Position())
    {
      return;
    }
    _position = element->Position();

    UpdateAnimationState();
    Repaint();
    RenderBlockFlow::UpdateFromElement();
  }

  RenderBox::LogicalExtentComputedValues
    RenderProgress::ComputeLogicalHeight(LayoutUnit logicalHeight, LayoutUnit logicalTop) const noexcept
  {
    auto computedValues = RenderBox::ComputeLogicalHeight(logicalHeight, logicalTop);
    // Without a native appearance, it's the element's inner part, as high as its style says.
    if (!css::computed::IsNativeAppearance(Style().UsedAppearance()))
    {
      return computedValues;
    }
    LayoutRect frame = FrameRect();
    if (IsHorizontalWritingMode())
    {
      frame.SetHeight(computedValues.Extent);
    }
    else
    {
      frame.SetWidth(computedValues.Extent);
    }
    SizeI frameSize = RenderTheme::Singleton().ProgressBarRectForBounds(SnappedRectI(frame)).Size();
    computedValues.Extent = LayoutUnit(IsHorizontalWritingMode() ? frameSize.Height() : frameSize.Width());
    return computedValues;
  }

  double RenderProgress::AnimationProgress() const noexcept
  {
    using Seconds = std::chrono::duration<double>;
    auto duration =
      std::chrono::duration_cast<Seconds>(RenderTheme::Singleton().AnimationDurationForProgressBar());
    krys_debug_assert(duration.count() > 0);
    if (!_animating)
    {
      return 0;
    }
    auto elapsed =
      std::chrono::duration_cast<Seconds>(MonotonicTime::Now() - ProgressElement()->AnimationStartTime());
    return std::fmod(elapsed.count(), duration.count()) / duration.count();
  }

  bool RenderProgress::IsDeterminate() const noexcept
  {
    return (HTMLProgressElement::IndeterminatePosition != Position()
            && HTMLProgressElement::InvalidPosition != Position());
  }

  void RenderProgress::AnimationTimerFired() noexcept
  {
    // FIXME: Ideally obtaining the repeat interval from Page is not RenderTheme-specific, but it
    // currently is as it also determines whether we animate at all.
    auto repeatInterval = RenderTheme::Singleton().AnimationRepeatIntervalForProgressBar(*this);
    MarkNodeForLayout(dom::LayoutMark::NeedsRepaint);
    Repaint();
    if (!_animationTimer.IsActive() && _animating)
    {
      _animationTimer.StartOneShot(repeatInterval);
    }
  }

  void RenderProgress::UpdateAnimationState() noexcept
  {
    auto repeatInterval = RenderTheme::Singleton().AnimationRepeatIntervalForProgressBar(*this);

    bool animating = css::computed::IsNativeAppearance(Style().UsedAppearance())
                     && repeatInterval > MonotonicTime::duration::zero() && !IsDeterminate();
    if (animating == _animating)
    {
      return;
    }

    _animating = animating;
    if (_animating)
    {
      _animationTimer.StartOneShot(repeatInterval);
    }
    else
    {
      _animationTimer.Stop();
    }
  }

  HTMLProgressElement *RenderProgress::ProgressElement() const noexcept
  {
    auto *element = GetElement();
    if (!element)
    {
      return nullptr;
    }

    if (auto *progressElement = DynamicDowncast<HTMLProgressElement>(*element))
    {
      return progressElement;
    }

    krys_debug_assert(dom::TreeTraversal::ShadowHost(*element));
    return Downcast<HTMLProgressElement>(dom::TreeTraversal::ShadowHost(*element));
  }
}
