/*
 * Copyright (C) 2016 Igalia, S.L.
 * All rights reserved.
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
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Web/Accessibility/AXNodeObject.hpp"

namespace krys::web
{
  /// @brief An object for an SVG element (or text in one), with SVG-AAM's roles and inclusion rules.
  /// @see https://w3c.github.io/svg-aam/
  class AXSVGObject : public AXNodeObject
  {
  private:
    bool _isSVGRoot {false};
    /// @brief For the root of an SVG image's document, the object of the image showing it, if any.
    WeakPtr<AXObject> _remoteParent;

  public:
    KRYS_NODISCARD static Ref<AXSVGObject> Create(AXId id, Node &node, AXObjectCache &cache) noexcept;

    ~AXSVGObject() noexcept override;

    KRYS_NODISCARD bool IsAccessibilitySVGObject() const noexcept final
    {
      return true;
    }

    /// @brief Whether this is an `svg` root's object.
    KRYS_NODISCARD bool IsAccessibilitySVGRoot() const noexcept final
    {
      return _isSVGRoot;
    }

    KRYS_NODISCARD AXObject *ParentObject() const noexcept override;

    /// @brief The object of the image showing this SVG image's root, if one is (its parent then).
    KRYS_NODISCARD AXObject *RemoteParent() const noexcept
    {
      return _remoteParent.get();
    }

    /// @brief Makes @p parent (an image's object) the parent of this SVG image's root.
    void SetRemoteParent(AXObject *parent) noexcept
    {
      krys_debug_assert(_isSVGRoot);
      _remoteParent = parent ? CreateWeakPtr(parent) : nullptr;
    }

    /// @brief Whether this is a root with something to expose: a title, description, text, role or label in
    /// it.
    KRYS_NODISCARD bool IsRootWithAccessibleContent() const noexcept;

    /// @brief The object of the image showing the SVG document that @p object is in, if one is.
    KRYS_NODISCARD static AXObject *ImageShowing(const AXObject &object) noexcept;

    /// @brief SVG-AAM's text alternative for @p element, after aria-labelledby and aria-label: its title
    /// child, an a's xlink:title, or the text alternative of what a use element refers to.
    /// @see https://w3c.github.io/svg-aam/#mapping_additional_nd
    KRYS_NODISCARD static DOMString TextAlternativeOf(const Element &element) noexcept;

    /// @brief SVG-AAM's description for @p element, after aria-describedby: its desc child, the description
    /// of what a use element refers to, or its title child if that isn't its name.
    /// @see https://w3c.github.io/svg-aam/#mapping_additional_nd
    KRYS_NODISCARD static DOMString DescriptionOf(const Element &element) noexcept;

  protected:
    AXSVGObject(AXId id, Node &node, AXObjectCache &cache, bool isSVGRoot) noexcept;

    KRYS_NODISCARD RectF RenderedBounds() const noexcept final;

    KRYS_NODISCARD AXRole DetermineAriaRoleAttribute() const noexcept final;

    KRYS_NODISCARD AXRole DetermineAccessibilityRole() noexcept override;

    KRYS_NODISCARD bool ComputeIsIgnored() const noexcept final;

  private:
    /// @brief Whether it's drawn where it is, rather than kept for something else to use, as what's in a
    /// `<defs>` is.
    KRYS_NODISCARD bool IsDrawn() const noexcept;

    /// @brief Whether the element has a `title` or `desc` child, which SVG-AAM says includes it.
    KRYS_NODISCARD bool HasTitleOrDescriptionChild() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::AXSVGObject)
  KRYS_NODISCARD static bool IsType(const krys::web::AXObject &object) noexcept
  {
    return object.IsAccessibilitySVGObject();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
