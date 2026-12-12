/*
 * Copyright (C) 2006 Apple Inc. All rights reserved.
 * Copyright (C) 2009 Torch Mobile Inc. http://www.torchmobile.com/
 * Copyright (C) 2012 Nokia Corporation and/or its subsidiary(-ies)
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

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Web/Rendering/HitTesting/HitTestSource.hpp"

namespace krys::web
{
  /// @brief What a hit test is for, and so what it may change: a pointer press or release, a move, a touch.
  class HitTestRequest
  {
  public:
    enum class Type : uint8
    {
      ReadOnly,
      Active,
      Move,
      Release,
      IgnoreCSSPointerEventsProperty,
      IgnoreClipping,
      SVGClipContent,
      TouchEvent,
      DisallowUserAgentShadowContent,
      DisallowUserAgentShadowContentExceptForImageOverlays,
      AllowFrameScrollbars,
      AllowChildFrameContent,
      AllowVisibleChildFrameContentOnly,
      ChildFrameHitTest,
      AccessibilityHitTest,
      // Collect a list of nodes instead of just one. Used for elementsFromPoint and rect-based tests.
      CollectMultipleElements,
      // When using list-based testing, continue hit testing even after a hit has been found.
      IncludeAllElementsUnderPoint,
      PenEvent,
      ForFixedContainerSampling,
      SkipTransformToRootFrameCoordinates,
    };

    constexpr static EnumSet<Type> DefaultTypes {Type::ReadOnly, Type::Active,
                                                 Type::DisallowUserAgentShadowContent};

  private:
    EnumSet<Type> _type;
    HitTestSource _source {HitTestSource::User};

  public:
    static void AssertConsistentType(EnumSet<Type> type) noexcept
    {
      krys_debug_assert(!type.ContainsAll(
        {Type::DisallowUserAgentShadowContentExceptForImageOverlays, Type::DisallowUserAgentShadowContent}));
      krys_debug_assert(!type.contains(Type::IncludeAllElementsUnderPoint)
                        || type.contains(Type::CollectMultipleElements));
      (void)type;
    }

    explicit HitTestRequest(HitTestSource source, EnumSet<Type> type = DefaultTypes) noexcept
        : _type(type), _source(source)
    {
      AssertConsistentType(type);
    }

    HitTestRequest(EnumSet<Type> type = DefaultTypes) noexcept : _type(type)
    {
      AssertConsistentType(type);
    }

    KRYS_NODISCARD bool ReadOnly() const noexcept
    {
      return _type.contains(Type::ReadOnly);
    }

    KRYS_NODISCARD bool Active() const noexcept
    {
      return _type.contains(Type::Active);
    }

    KRYS_NODISCARD bool Move() const noexcept
    {
      return _type.contains(Type::Move);
    }

    KRYS_NODISCARD bool Release() const noexcept
    {
      return _type.contains(Type::Release);
    }

    KRYS_NODISCARD bool IgnoreCSSPointerEventsProperty() const noexcept
    {
      return _type.contains(Type::IgnoreCSSPointerEventsProperty);
    }

    KRYS_NODISCARD bool IgnoreClipping() const noexcept
    {
      return _type.contains(Type::IgnoreClipping);
    }

    KRYS_NODISCARD bool SVGClipContent() const noexcept
    {
      return _type.contains(Type::SVGClipContent);
    }

    KRYS_NODISCARD bool TouchEvent() const noexcept
    {
      return _type.contains(Type::TouchEvent);
    }

    KRYS_NODISCARD bool MouseEvent() const noexcept
    {
      return !TouchEvent() && !PenEvent();
    }

    KRYS_NODISCARD bool PenEvent() const noexcept
    {
      return _type.contains(Type::PenEvent);
    }

    KRYS_NODISCARD bool DisallowsUserAgentShadowContent() const noexcept
    {
      return _type.contains(Type::DisallowUserAgentShadowContent);
    }

    KRYS_NODISCARD bool DisallowsUserAgentShadowContentExceptForImageOverlays() const noexcept
    {
      return _type.contains(Type::DisallowUserAgentShadowContentExceptForImageOverlays);
    }

    KRYS_NODISCARD bool AllowsFrameScrollbars() const noexcept
    {
      return _type.contains(Type::AllowFrameScrollbars);
    }

    KRYS_NODISCARD bool AllowsChildFrameContent() const noexcept
    {
      return _type.contains(Type::AllowChildFrameContent);
    }

    KRYS_NODISCARD bool AllowsVisibleChildFrameContent() const noexcept
    {
      return _type.contains(Type::AllowVisibleChildFrameContentOnly);
    }

    KRYS_NODISCARD bool AllowsAnyFrameContent() const noexcept
    {
      return AllowsChildFrameContent() || AllowsVisibleChildFrameContent();
    }

    KRYS_NODISCARD bool IsChildFrameHitTest() const noexcept
    {
      return _type.contains(Type::ChildFrameHitTest);
    }

    KRYS_NODISCARD bool ResultIsElementList() const noexcept
    {
      return _type.contains(Type::CollectMultipleElements);
    }

    KRYS_NODISCARD bool IncludesAllElementsUnderPoint() const noexcept
    {
      return _type.contains(Type::IncludeAllElementsUnderPoint);
    }

    KRYS_NODISCARD bool UserTriggered() const noexcept
    {
      return _source == HitTestSource::User;
    }

    KRYS_NODISCARD bool IsForFixedContainerSampling() const noexcept
    {
      return _type.contains(Type::ForFixedContainerSampling);
    }

    // Convenience functions
    KRYS_NODISCARD bool TouchMove() const noexcept
    {
      return Move() && TouchEvent();
    }

    KRYS_NODISCARD bool TouchRelease() const noexcept
    {
      return Release() && TouchEvent();
    }

    KRYS_NODISCARD EnumSet<Type> GetType() const noexcept
    {
      return _type;
    }
  };

  /// @brief Whether @p style leaves its renderer visible to @p request, before `pointer-events`:
  /// user-triggered requests use the used visibility.
  KRYS_NODISCARD bool IsVisibleToHitTesting(const css::ComputedStyle &style,
                                            const HitTestRequest &request) noexcept;
}
