/*
 * Copyright (C) 2024 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1.  Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 * 2.  Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/CSS/Shadow/ResolvedScopedName.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutSize.hpp"

namespace krys::web
{
  class Document;
  class Element;
  class RenderBoxModelObject;
}

namespace krys::web::css
{
  class ComputedStyle;

  enum class AnchorPositionResolutionStage : uint8
  {
    FindAnchors,
    ResolveAnchorFunctions,
    Resolved,
    Positioned,
  };

  using AnchorElements = HashMap<ResolvedScopedName, WeakPtr<web::Element>>;

  struct AnchorPositionedState
  {
    css::AnchorElements AnchorElements;
    HashSet<ResolvedScopedName> AnchorNames;
    AnchorPositionResolutionStage Stage {AnchorPositionResolutionStage::FindAnchors};
  };

  using AnchorPositionedKey = Pair<RefPtr<const web::Element>, Maybe<PseudoElementIdentifier>>;

  /// @brief Hashes an anchor-positioned element or pseudo-element, for maps keyed by it.
  struct AnchorPositionedKeyHash
  {
    KRYS_NODISCARD size_t operator()(const AnchorPositionedKey &key) const noexcept
    {
      return CombineFastHashes(key.first.get(), key.second);
    }
  };

  /// @brief What @p element, which may be a `::before` or `::after`, is keyed by.
  KRYS_NODISCARD AnchorPositionedKey AnchorPositionedKeyOf(const web::Element &element) noexcept;

  using AnchorPositionedStates =
    HashMap<AnchorPositionedKey, UniquePtr<AnchorPositionedState>, AnchorPositionedKeyHash>;

  using AnchorsForAnchorName = HashMap<ResolvedScopedName, List<Ref<web::Element>>>;

  struct ResolvedAnchor
  {
    WeakPtr<web::Element> Element;
    WeakPtr<RenderBoxModelObject> Renderer;
    ResolvedScopedName Name;
  };

  struct AnchorPositionedToAnchorEntry
  {
    // The anchor-positioned element: the map is keyed by its address, and this tells a destroyed element from
    // a new one at the same address.
    WeakPtr<web::Element> Element;

    // The pseudo-element identifier can be used to access the AnchorPositionedState struct of the current
    // element in an AnchorPositionedStates map, in combination with the relevant Element object.
    Maybe<css::PseudoElementIdentifier> PseudoElementIdentifier;

    List<ResolvedAnchor> Anchors;

    /// @brief How far its default anchor had been scrolled when it was last positioned by it.
    LayoutSize RememberedScroll;
  };

  using AnchorPositionedToAnchorMap = HashMap<const web::Element *, AnchorPositionedToAnchorEntry>;
  using AnchorToAnchorPositionedMap = HashMap<const RenderBoxModelObject *, List<Ref<web::Element>>>;

  /// @brief Finds the anchors that the anchor-positioned elements in @p document refer to, now that layout
  /// has given them geometry, and moves their states on to resolving their anchor functions.
  /// @see https://drafts.csswg.org/css-anchor-position-1/#target
  void UpdateAnchorPositioningStatesAfterInterleavedLayout(Document &document,
                                                           AnchorPositionedStates &states) noexcept;

  /// @brief @p toAnchorMap inverted: the anchor-positioned elements of each anchor.
  KRYS_NODISCARD AnchorToAnchorPositionedMap
    MakeAnchorPositionedForAnchorMap(AnchorPositionedToAnchorMap &toAnchorMap) noexcept;

  /// @brief Whether a box with @p style can be an anchor: it has an `anchor-name`.
  KRYS_NODISCARD bool IsAnchor(const ComputedStyle &style) noexcept;

  /// @brief Whether a box with @p style is positioned against an anchor, by anchor functions or in layout.
  KRYS_NODISCARD bool IsAnchorPositioned(const ComputedStyle &style) noexcept;

  /// @brief Whether a box with @p style uses anchor functions, which are resolved while building its style.
  KRYS_NODISCARD bool IsStyleTimeAnchorPositioned(const ComputedStyle &style) noexcept;

  /// @brief Whether a box with @p style uses `position-area` or `anchor-center`, which layout resolves
  /// against its default anchor.
  KRYS_NODISCARD bool IsLayoutTimeAnchorPositioned(const ComputedStyle &style) noexcept;
}
