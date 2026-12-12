/*
 * This file is part of the select element renderer in WebCore.
 *
 * Copyright (C) 2010 Nokia Corporation and/or its subsidiary(-ies).
 * Copyright (C) 2006, 2007, 2008, 2009, 2010, 2011, 2015 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Platform/Choosers/PopupMenu.hpp"
#include "Krystal.Web/Platform/Choosers/PopupMenuClient.hpp"
#include "Krystal.Web/Rendering/RenderFlexibleBox.hpp"

namespace krys::web
{
  class HTMLSelectElement;
  class RenderText;

  /// @brief The renderer of a select drawn as a drop-down: the selected option's text in an anonymous block,
  /// with a popup menu of the options.
  class RenderMenuList final : public RenderFlexibleBox, private PopupMenuClient
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(RenderMenuList);

  private:
    WeakPtr<RenderText> _buttonText;
    WeakPtr<RenderBlock> _innerBlock;

    bool _needsOptionsWidthUpdate {true};
    int32 _optionsWidth {0};

    Maybe<int32> _lastActiveIndex;

    UniquePtr<css::ComputedStyle> _optionStyle;

    RefPtr<PopupMenu> _popup;
    bool _popupIsVisible {false};

  public:
    RenderMenuList(HTMLSelectElement &element, css::ComputedStyle &&style) noexcept;

    ~RenderMenuList() noexcept override;

    KRYS_NODISCARD HTMLSelectElement &SelectElement() const noexcept;

    KRYS_NODISCARD bool PopupIsVisible() const noexcept
    {
      return _popupIsVisible;
    }

    void ShowPopup() noexcept;

    void HidePopup() noexcept;

    void SetOptionsChanged(bool changed) noexcept
    {
      _needsOptionsWidthUpdate = changed;
    }

    void DidSetSelectedIndex(int32 listIndex) noexcept;

    KRYS_NODISCARD utf8_string Text() const noexcept;

    KRYS_NODISCARD RenderBlock *InnerRenderer() const noexcept
    {
      return _innerBlock.get();
    }

    void SetInnerRenderer(RenderBlock &innerRenderer) noexcept;

    void DidAttachChild(RenderObject &child, RenderObject *beforeChild) noexcept;

  private:
    void WillBeDestroyed() noexcept override;

    KRYS_NODISCARD bool CreatesAnonymousWrapper() const noexcept override
    {
      return true;
    }

    void UpdateFromElement() noexcept override;

    KRYS_NODISCARD LayoutRect ControlClipRect(const LayoutPoint &additionalOffset) const noexcept override;

    KRYS_NODISCARD bool HasControlClip() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD bool CanHaveGeneratedChildren() const noexcept override
    {
      return false;
    }

    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderMenuList";
    }

    void ComputeIntrinsicLogicalWidths(LayoutUnit &minLogicalWidth,
                                       LayoutUnit &maxLogicalWidth) const noexcept override;

    void ComputePreferredLogicalWidths() noexcept override;

    void StyleDidChange(css::StyleDifference diff, const css::ComputedStyle *oldStyle) noexcept override;

#pragma region PopupMenuClient

    void ValueChanged(uint32 listIndex, bool fireOnChange = true) noexcept override;

    KRYS_NODISCARD utf8_string ItemText(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD utf8_string ItemToolTip(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD utf8_string ItemAccessibilityText(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD bool ItemIsEnabled(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD PopupMenuStyle ItemStyle(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD PopupMenuStyle MenuStyle() const noexcept override;

    KRYS_NODISCARD LayoutUnit ClientPaddingLeft() const noexcept override;

    KRYS_NODISCARD LayoutUnit ClientPaddingRight() const noexcept override;

    KRYS_NODISCARD int32 ListSize() const noexcept override;

    KRYS_NODISCARD int32 SelectedIndex() const noexcept override;

    void PopupDidHide() noexcept override;

    KRYS_NODISCARD bool ItemIsSeparator(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD bool ItemIsLabel(uint32 listIndex) const noexcept override;

    KRYS_NODISCARD bool ItemIsSelected(uint32 listIndex) const noexcept override;

    void SetTextFromItem(uint32 listIndex) noexcept override;

#pragma endregion

    KRYS_NODISCARD bool HasLineIfEmpty() const noexcept override
    {
      return true;
    }

    KRYS_NODISCARD Maybe<LayoutUnit> FirstLineBaseline() const noexcept override
    {
      // NOLINTNEXTLINE(bugprone-parent-virtual-call): as WebKit.
      return RenderBlock::FirstLineBaseline();
    }

    void GetItemBackgroundColor(uint32 listIndex, Colour &itemBackgroundColor,
                                bool &itemHasCustomBackgroundColor) const noexcept;

    void AdjustInnerStyle() noexcept;

    void SetText(const utf8_string &text) noexcept;

    void SetTextFromOption(int32 optionIndex) noexcept;

    void UpdateOptionsWidth() noexcept;

    void DidUpdateActiveOption(int32 optionIndex) noexcept;

    KRYS_NODISCARD bool IsFlexibleBoxImpl() const noexcept override
    {
      return true;
    }
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::RenderMenuList)

  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsRenderMenuList();
  }

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
