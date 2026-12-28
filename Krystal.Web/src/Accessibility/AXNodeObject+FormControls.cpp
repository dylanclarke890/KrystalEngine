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

#include "Krystal.Web/Accessibility/AXNodeObject.hpp"
#include "Krystal.Web/Accessibility/AXObjectCache.hpp"
#include "Krystal.Web/Accessibility/AXPart.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMeterElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptGroupElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLProgressElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/SpinButtonElement.hpp"
#include "Krystal.Web/Infra/StringAlgorithms.hpp"
#include "Krystal.Web/Painting/Placement/FragmentPlacement.hpp"
#include "Krystal.Web/Painting/Placement/ListBoxRows.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderListBox.hpp"
#include "Krystal.Web/Rendering/FormControls/RenderMenuList.hpp"
#include "Krystal.Web/Rendering/RenderElement.hpp"
#include "Krystal.Web/Rendering/RenderObject.hpp"

#include <algorithm>

// What accessibility goes by for form controls besides their attributes: their values, and the parts and
// options that are their children.
namespace krys::web
{
  Maybe<AXRole> AXNodeObject::NativeControlRole() const noexcept
  {
    auto *node = GetNode();
    if (Is<HTMLProgressElement>(node))
    {
      return AXRole::ProgressIndicator;
    }
    if (Is<HTMLMeterElement>(node))
    {
      return AXRole::Meter;
    }
    if (IsNativeSlider())
    {
      return AXRole::Slider;
    }
    if (IsMenuList())
    {
      return AXRole::PopUpButton;
    }
    if (auto *select = SelectOfOption())
    {
      return select->UsesMenuList() ? AXRole::MenuListOption : AXRole::ListBoxOption;
    }
    return null;
  }

  Maybe<AXNodeObject::NativeRange> AXNodeObject::RangeOfNativeControl() const noexcept
  {
    auto *node = GetNode();
    if (auto *input = DynamicDowncast<HTMLInputElement>(node); input && input->IsRangeControl())
    {
      return NativeRange {static_cast<float>(input->ValueAsNumber()), static_cast<float>(input->Minimum()),
                          static_cast<float>(input->Maximum())};
    }
    if (auto *progress = DynamicDowncast<HTMLProgressElement>(node))
    {
      // An indeterminate progress bar has a position of -1.
      // @see https://html.spec.whatwg.org/multipage/form-elements.html#dom-progress-position
      return NativeRange {progress->Position() >= 0 ? static_cast<float>(progress->Value()) : 0.f, 0.f,
                          static_cast<float>(progress->Max())};
    }
    if (auto *meter = DynamicDowncast<HTMLMeterElement>(node))
    {
      return NativeRange {static_cast<float>(meter->Value()), static_cast<float>(meter->Min()),
                          static_cast<float>(meter->Max())};
    }
    return null;
  }

  bool AXNodeObject::IsNativeSlider() const noexcept
  {
    auto *input = DynamicDowncast<HTMLInputElement>(GetNode());
    return input && input->IsRangeControl() && Renderer();
  }

  Maybe<AXOrientation> AXNodeObject::ExplicitOrientation() const noexcept
  {
    if (auto orientation = OrientationFromARIA(); orientation || !IsNativeSlider())
    {
      return orientation;
    }
    const auto *style = Style();
    const auto appearance = style ? style->UsedAppearance() : css::computed::Appearance::SliderHorizontal;
    return appearance == css::computed::Appearance::SliderThumbVertical
               || appearance == css::computed::Appearance::SliderVertical
             ? AXOrientation::Vertical
             : AXOrientation::Horizontal;
  }

  void AXNodeObject::AddPart(AXPartType type) noexcept
  {
    auto *cache = AxObjectCache();
    if (!cache)
    {
      return;
    }
    auto part = ShareRef(*cache->CreatePart(type, *this));
    if (part->IsIgnored())
    {
      cache->Remove(part->ObjectID());
      return;
    }
    AddChild(part.get());
  }

  bool AXNodeObject::AddNativeControlChildren() noexcept
  {
    // Their user agent shadow trees aren't exposed: only the parts that stand for them.
    if (IsNativeSlider())
    {
      AddPart(AXPartType::SliderThumb);
      return true;
    }
    if (IsMenuList())
    {
      if (auto *cache = AxObjectCache())
      {
        AddChild(cache->CreatePart(AXPartType::MenuListPopup, *this), DescendIfIgnored::No);
      }
      return true;
    }
    if (IsNativeTextControl())
    {
      auto *input = DynamicDowncast<HTMLInputElement>(GetNode());
      if (input && input->InnerSpinButtonElement())
      {
        AddPart(AXPartType::SpinButton);
      }
      return true;
    }
    return SelectOfOption() != nullptr;
  }

  bool AXNodeObject::IsMenuList() const noexcept
  {
    auto *select = DynamicDowncast<HTMLSelectElement>(GetNode());
    return select && select->UsesMenuList() && Renderer();
  }

  AXPart *AXNodeObject::MenuListPopup() const noexcept
  {
    if (IsMenuList())
    {
      const_cast<AXNodeObject *>(this)->UpdateChildrenIfNecessary();
    }
    return ExistingMenuListPopup();
  }

  AXPart *AXNodeObject::ExistingMenuListPopup() const noexcept
  {
    auto *part =
      IsMenuList() && !_children.empty() ? DynamicDowncast<AXPart>(_children.front().get()) : nullptr;
    return part && part->Type() == AXPartType::MenuListPopup ? part : nullptr;
  }

  bool AXNodeObject::IsCollapsed() const noexcept
  {
    auto *select = IsMenuList() ? DynamicDowncast<HTMLSelectElement>(GetNode()) : nullptr;
    return select && !select->IsPopupVisible();
  }

  void AXNodeObject::DidUpdateActiveOption(int32 optionIndex) noexcept
  {
    auto *cache = AxObjectCache();
    if (!cache)
    {
      return;
    }
    // Its options may not have objects yet.
    if (auto *popup = MenuListPopup())
    {
      const auto &options = popup->Children();
      if (optionIndex >= 0 && static_cast<size_t>(optionIndex) < options.size())
      {
        auto option = options[static_cast<size_t>(optionIndex)];
        cache->PostNotification(option.get(), AXNotification::FocusedUIElementChanged);
        cache->PostNotification(option.get(), AXNotification::MenuListItemSelected);
      }
    }
    cache->PostNotification(this, AXNotification::MenuListValueChanged);
  }

  bool AXNodeObject::Press() noexcept
  {
    auto *select = IsMenuList() ? DynamicDowncast<HTMLSelectElement>(GetNode()) : nullptr;
    if (!select)
    {
      return AXObject::Press();
    }
    auto notification = AXNotification::PressDidFail;
    if (!select->IsDisabledFormControl())
    {
      if (select->IsPopupVisible())
      {
        select->HidePopup();
      }
      else
      {
        select->ShowPopup();
      }
      notification = AXNotification::PressDidSucceed;
    }
    if (auto *cache = AxObjectCache())
    {
      cache->PostNotification(select, notification);
    }
    return true;
  }

  HTMLSelectElement *AXNodeObject::SelectOfOption() const noexcept
  {
    auto *node = GetNode();
    if (auto *option = DynamicDowncast<HTMLOptionElement>(node))
    {
      return option->OwnerSelectElement();
    }
    auto *group = DynamicDowncast<HTMLOptGroupElement>(node);
    return group ? group->OwnerSelectElement() : nullptr;
  }

  AXObject *AXNodeObject::ParentOfOption(HTMLSelectElement &select) const noexcept
  {
    auto *cache = AxObjectCache();
    auto *object = cache ? cache->GetOrCreate(select) : nullptr;
    if (!select.UsesMenuList())
    {
      return object;
    }
    auto *menuList = DynamicDowncast<AXNodeObject>(object);
    return menuList ? menuList->MenuListPopup() : nullptr;
  }

  bool AXNodeObject::IsOptionIgnored(const HTMLSelectElement &select) const noexcept
  {
    if (IsIgnoredByDefault())
    {
      return true;
    }
    if (select.UsesMenuList())
    {
      return false;
    }
    auto *parent = ParentObject();
    return !parent || parent->IsIgnored();
  }

  bool AXNodeObject::IsOptionEnabled(const HTMLSelectElement &select) const noexcept
  {
    auto *option = DynamicDowncast<HTMLOptionElement>(GetNode());
    if (select.UsesMenuList())
    {
      return option && !option->OwnElementDisabled();
    }
    return option
           && !infra::StringAlgorithms::ASCIICaseInsensitiveMatch(GetAttribute(u8"aria-disabled"), u8"true")
           && !HasAttribute(u8"disabled");
  }

  bool AXNodeObject::CanSetSelectedAttribute() const noexcept
  {
    auto *select = SelectOfOption();
    auto *option = DynamicDowncast<HTMLOptionElement>(GetNode());
    if (!select || !option)
    {
      return false;
    }
    return select->UsesMenuList() ? IsEnabled()
                                  : !option->IsDisabledFormControl() && !select->IsDisabledFormControl();
  }

  void AXNodeObject::SetSelected(bool selected) noexcept
  {
    if (!CanSetSelectedAttribute())
    {
      return;
    }
    auto option = ShareRef(Downcast<HTMLOptionElement>(*GetNode()));
    auto select = ShareRef(*SelectOfOption());
    if (select->UsesMenuList())
    {
      option->Selected(selected);
      return;
    }
    if (option->Selected() == selected)
    {
      return;
    }
    const auto &items = select->ListItems();
    const auto it = std::ranges::find_if(items, [&](const auto &item) { return item.get() == option.get(); });
    if (it != items.end())
    {
      select->AccessKeySetSelectedIndex(select->ListToOptionIndex(static_cast<int32>(it - items.begin())));
    }
  }

  DOMString AXNodeObject::StringValueOfOption(const HTMLSelectElement &select) const noexcept
  {
    if (!select.UsesMenuList())
    {
      if (auto label = GetAttributeTrimmed(u8"aria-label"); !label.empty())
      {
        return label;
      }
    }
    auto *node = GetNode();
    if (auto *option = DynamicDowncast<HTMLOptionElement>(node))
    {
      return option->Label();
    }
    auto *group = DynamicDowncast<HTMLOptGroupElement>(node);
    return group ? group->GroupLabelText() : DOMString {};
  }

  LayoutRect AXNodeObject::BoundsOfOption(HTMLSelectElement &select) const noexcept
  {
    auto *cache = AxObjectCache();
    auto *object = cache ? cache->GetOrCreate(select) : nullptr;
    if (!object)
    {
      return {};
    }
    // The host shows a menu list's pop-up, not the page, so its options are where it is.
    if (select.UsesMenuList())
    {
      return object->ElementRect();
    }
    const auto &items = select.ListItems();
    const auto it = std::ranges::find_if(items, [&](const auto &item) { return item.get() == GetNode(); });
    if (it == items.end())
    {
      return {};
    }
    const auto index = static_cast<int32>(it - items.begin());
    const auto location = object->ElementRect().Location();
    if (const auto *placement = painting::PlacementOf(select))
    {
      const auto rows = painting::ListBoxRows::Of(*placement, select);
      auto rect = rows ? rows->RectOf(index) : LayoutRect();
      rect.MoveBy(location);
      return rect;
    }
    const auto *listBox = DynamicDowncast<RenderListBox>(select.Renderer());
    return listBox ? listBox->ItemBoundingBoxRect(location, index) : LayoutRect();
  }
}
