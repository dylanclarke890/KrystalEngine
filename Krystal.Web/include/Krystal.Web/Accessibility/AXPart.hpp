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

#pragma once

#include "Krystal.Web/Accessibility/AXObject.hpp"

namespace krys::web
{
  /// @brief What an `AXPart` stands for.
  enum class AXPartType : uint8
  {
    SliderThumb,
    /// @brief A number input's spin button, and the two buttons it's made of.
    SpinButton,
    SpinButtonIncrement,
    SpinButtonDecrement,
    /// @brief What a drop-down `<select>` opens, which holds its options.
    MenuListPopup,
    /// @brief A list item's marker.
    ListMarker,
    Scrollbar,
  };

  /// @brief An object for a part of a control or a view that has no node to be the object of. What it's a
  /// part of makes it, with its other children.
  class AXPart : public AXObject
  {
  private:
    AXPartType _type;

  protected:
    WeakPtr<AXObject> _parent;

  public:
    KRYS_NODISCARD static Ref<AXPart> Create(AXId id, AXPartType type, AXObject &parent,
                                             AXObjectCache &cache) noexcept;

    ~AXPart() noexcept override;

    KRYS_NODISCARD AXPartType Type() const noexcept
    {
      return _type;
    }

    KRYS_NODISCARD bool IsDetached() const noexcept override
    {
      return !AxObjectCache();
    }

    KRYS_NODISCARD bool IsPart() const noexcept final
    {
      return true;
    }

    KRYS_NODISCARD AXObject *ParentObject() const noexcept override
    {
      return _parent.get();
    }

    void SetParent(AXObject *parent) noexcept
    {
      _parent = CreateWeakPtr(parent);
    }

    void DetachFromParent() noexcept override
    {
      _parent = nullptr;
    }

    KRYS_NODISCARD bool IsEnabled() const noexcept override;

    KRYS_NODISCARD LayoutRect ElementRect() const noexcept override;

    KRYS_NODISCARD DOMString StringValue() const noexcept override;

    KRYS_NODISCARD bool IsOffScreen() const noexcept override;

    /// @brief Steps the number input, for a spin button's buttons.
    bool Press() noexcept override;

    void AddChildren() noexcept override;

    void ClearChildren() noexcept override;

    void SetNeedsToUpdateChildren() noexcept override;

    void SetNeedsToUpdateSubtree() noexcept override;

    KRYS_NODISCARD bool NeedsToUpdateChildren() const noexcept override
    {
      return _childrenDirty;
    }

    void UpdateChildrenIfNecessary() noexcept override;

    /// @brief Takes the options out of a pop-up that are no longer in the document, and adds new ones.
    void UpdateOptions() noexcept;

  protected:
    AXPart(AXId id, AXPartType type, AXObject *parent, AXObjectCache &cache) noexcept;

    KRYS_NODISCARD AXRole DetermineAccessibilityRole() noexcept override;

    KRYS_NODISCARD bool ComputeIsIgnored() const noexcept override;

  private:
    /// @brief The node of what it's a part of.
    KRYS_NODISCARD Node *ControlNode() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::AXPart)
  KRYS_NODISCARD static bool IsType(const krys::web::AXObject &object) noexcept
  {
    return object.IsPart();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
