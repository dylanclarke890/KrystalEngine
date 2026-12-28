/*
 * Copyright (C) 2009 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 * 3.  Neither the name of Apple Inc. ("Apple") nor the names of
 *     its contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE AND ITS CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Accessibility/AXPart.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Web/Accessibility/AXNodeObject.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Editing/RenderedContent.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/SpinButtonElement.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"

namespace krys::web
{
  Ref<AXPart> AXPart::Create(AXId id, AXPartType type, AXObject &parent, AXObjectCache &cache) noexcept
  {
    return AdoptRef(*new AXPart(id, type, &parent, cache));
  }

  AXPart::AXPart(AXId id, AXPartType type, AXObject *parent, AXObjectCache &cache) noexcept
      : AXObject(id, cache), _type(type), _parent(CreateWeakPtr(parent))
  {
  }

  AXPart::~AXPart() noexcept = default;

  AXRole AXPart::DetermineAccessibilityRole() noexcept
  {
    switch (_type)
    {
      case AXPartType::SliderThumb:         return AXRole::SliderThumb;
      case AXPartType::SpinButton:          return AXRole::SpinButton;
      case AXPartType::SpinButtonIncrement:
      case AXPartType::SpinButtonDecrement: return AXRole::SpinButtonPart;
      case AXPartType::MenuListPopup:       return AXRole::MenuListPopup;
      case AXPartType::ListMarker:          return AXRole::ListMarker;
      case AXPartType::Scrollbar:           return AXRole::ScrollBar;
    }
    krys_unreachable();
  }

  Node *AXPart::ControlNode() const noexcept
  {
    for (auto *ancestor = _parent.get(); ancestor; ancestor = ancestor->ParentObject())
    {
      if (auto *node = ancestor->GetNode())
      {
        return node;
      }
    }
    return nullptr;
  }

  bool AXPart::ComputeIsIgnored() const noexcept
  {
    if (IsIgnoredByDefault())
    {
      return true;
    }
    auto *parent = _type == AXPartType::ListMarker ? ParentObjectUnignored() : nullptr;
    return parent && !parent->IsListItem();
  }

  DOMString AXPart::StringValue() const noexcept
  {
    auto *item = _type == AXPartType::ListMarker ? DynamicDowncast<Element>(ControlNode()) : nullptr;
    return item ? ListMarkerText(*item) : DOMString {};
  }

  bool AXPart::IsOffScreen() const noexcept
  {
    auto *item = _type == AXPartType::ListMarker ? ControlNode() : nullptr;
    auto *view = item ? item->NodeDocument().View() : nullptr;
    return view && !view->VisibleContentRect().Intersects(SnappedRectI(ElementRect()));
  }

  bool AXPart::IsEnabled() const noexcept
  {
    return _type != AXPartType::MenuListPopup || (_parent && _parent->IsEnabled());
  }

  LayoutRect AXPart::ElementRect() const noexcept
  {
    const auto boundsOf = [](const Element *element)
    {
      auto *renderer = element ? element->Renderer() : nullptr;
      return renderer ? LayoutRect(renderer->AbsoluteBoundingBoxRect()) : LayoutRect();
    };
    auto *input = DynamicDowncast<HTMLInputElement>(ControlNode());
    switch (_type)
    {
      case AXPartType::SliderThumb: return boundsOf(input ? input->SliderThumbElement() : nullptr);
      case AXPartType::SpinButton:  return boundsOf(input ? input->InnerSpinButtonElement() : nullptr);
      case AXPartType::SpinButtonIncrement:
      case AXPartType::SpinButtonDecrement:
      {
        // Each is half of the spin button.
        auto rect = _parent ? _parent->ElementRect() : LayoutRect();
        if (_type == AXPartType::SpinButtonDecrement)
        {
          rect.SetY(rect.Y() + rect.Height() / 2);
        }
        rect.SetHeight(rect.Height() / 2);
        return rect;
      }
      case AXPartType::ListMarker:
      {
        auto *item = DynamicDowncast<Element>(ControlNode());
        return item ? LayoutRect(ListMarkerBoundsInDocument(*item)) : LayoutRect();
      }
      // The host shows it, not the page.
      case AXPartType::MenuListPopup:
      case AXPartType::Scrollbar:     return {};
    }
    krys_unreachable();
  }

  bool AXPart::Press() noexcept
  {
    if (_type != AXPartType::SpinButtonIncrement && _type != AXPartType::SpinButtonDecrement)
    {
      return AXObject::Press();
    }
    auto *input = DynamicDowncast<HTMLInputElement>(ControlNode());
    auto spinButton = ShareRefPtr(
      input ? DynamicDowncast<html::SpinButtonElement>(input->InnerSpinButtonElement()) : nullptr);
    if (!spinButton)
    {
      return false;
    }
    spinButton->Step(_type == AXPartType::SpinButtonIncrement ? 1 : -1);
    return true;
  }

  void AXPart::AddChildren() noexcept
  {
    _childrenInitialized = true;
    auto *cache = AxObjectCache();
    if (!cache)
    {
      return;
    }
    if (_type == AXPartType::SpinButton)
    {
      AddChild(cache->CreatePart(AXPartType::SpinButtonIncrement, *this));
      AddChild(cache->CreatePart(AXPartType::SpinButtonDecrement, *this));
      return;
    }
    auto *select =
      _type == AXPartType::MenuListPopup ? DynamicDowncast<HTMLSelectElement>(ControlNode()) : nullptr;
    if (!select)
    {
      return;
    }
    for (const auto &item : select->ListItems())
    {
      if (Is<HTMLOptionElement>(item.get()) && item->IsConnected())
      {
        AddChild(cache->GetOrCreate(*item), DescendIfIgnored::No);
      }
    }
  }

  void AXPart::ClearChildren() noexcept
  {
    List<AXId> parts;
    for (const auto &child : _children)
    {
      if (child->IsPart())
      {
        parts.push_back(child->ObjectID());
      }
    }
    AXObject::ClearChildren();
    if (auto *cache = AxObjectCache())
    {
      for (auto id : parts)
      {
        cache->Remove(id);
      }
    }
  }

  void AXPart::SetNeedsToUpdateChildren() noexcept
  {
    _childrenDirty = _type == AXPartType::MenuListPopup;
  }

  void AXPart::SetNeedsToUpdateSubtree() noexcept
  {
    _subtreeDirty = _type == AXPartType::MenuListPopup;
  }

  void AXPart::UpdateChildrenIfNecessary() noexcept
  {
    if (_childrenDirty || _subtreeDirty)
    {
      UpdateOptions();
      _childrenDirty = false;
      _subtreeDirty = false;
      return;
    }
    AXObject::UpdateChildrenIfNecessary();
  }

  void AXPart::UpdateOptions() noexcept
  {
    auto *cache = AxObjectCache();
    if (!cache || _type != AXPartType::MenuListPopup)
    {
      return;
    }
    // Options no longer in the document lose their objects (their nodes may live on).
    List<AXId> gone;
    for (const auto &child : _children)
    {
      auto *node = child->GetNode();
      if (!node || !node->IsConnected())
      {
        gone.push_back(child->ObjectID());
      }
    }
    ClearChildren();
    for (auto id : gone)
    {
      cache->Remove(id);
    }
    AddChildren();
  }
}
