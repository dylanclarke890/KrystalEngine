/*
 * Copyright (C) 2018-2025 Apple Inc. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. AND ITS CONTRIBUTORS ``AS IS''
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL APPLE INC. OR ITS CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/HashSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeCheckedPtr.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/CheckedPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutBoxGeometry.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/Graphics/Geometry/LayoutPoint.hpp"

namespace krys::web
{
  class Document;
}

namespace krys::web::layout_integration
{
  enum class LogicalHeightType : uint8;
  enum class LogicalWidthType : uint8;
}

namespace krys::web::layout
{
  class BlockFormattingState;
  class FormattingState;
  class InlineContentCache;
  class InlineLayoutState;

  /// @brief The geometry of the layout boxes, and the formatting states of their formatting contexts.
  // FIXME: The table formatting states, once there's a table formatting context.
  class LayoutState : public CanMakeWeakPtr<LayoutState>, public CanMakeCheckedPtr<LayoutState>
  {
    KRYS_NON_COPY_MOVABLE(LayoutState);
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(LayoutState);

  public:
    // Primary layout state has a direct geometry cache in layout boxes.
    enum class Type : uint8
    {
      Primary,
      Secondary,
    };

    using FormattingContextLayoutFunction =
      Func<void(const ElementBox &, Maybe<LayoutUnit>, Maybe<LayoutUnit>, LayoutState &)>;
    using FormattingContextLogicalWidthFunction =
      Func<LayoutUnit(const ElementBox &, layout_integration::LogicalWidthType)>;
    using FormattingContextLogicalHeightFunction =
      Func<LayoutUnit(const ElementBox &, layout_integration::LogicalHeightType)>;
    using FormattingContextLayoutForBlockInInlineFunction =
      Func<void(const ElementBox &, LayoutPoint, InlineLayoutState &, LayoutState &)>;

    enum class QuirksMode : uint8
    {
      No,
      Limited,
      Yes,
    };

  private:
    const Type _type;

    HashMap<const ElementBox *, UniquePtr<BlockFormattingState>> _blockFormattingStates;
    /// @brief A secondary state's inline content; the primary's is kept on the boxes.
    HashMap<const ElementBox *, UniquePtr<InlineContentCache>> _inlineContentCaches;

    /// @brief If this one uses that on the boxes though it's secondary, those whose it has so far.
    Maybe<HashSet<const ElementBox *>> _boxesWithInlineContent;

    HashMap<const Box *, UniquePtr<BoxGeometry>> _layoutBoxToBoxGeometry;
    HashMap<const Box *, UniquePtr<BoxGeometry>> _firstLineGeometries;
    QuirksMode _quirksMode {QuirksMode::No};

    const CheckedRef<const ElementBox> _rootContainer;

    FormattingContextLayoutFunction _formattingContextLayoutFunction;
    FormattingContextLogicalWidthFunction _formattingContextLogicalWidthFunction;
    FormattingContextLogicalHeightFunction _formattingContextLogicalHeightFunction;
    FormattingContextLayoutForBlockInInlineFunction _formattingContextLayoutForBlockInInlineFunction;

  public:
    LayoutState(const Document &document, const ElementBox &rootContainer, Type type,
                FormattingContextLayoutFunction &&formattingContextLayoutFunction,
                FormattingContextLogicalWidthFunction &&formattingContextLogicalWidthFunction,
                FormattingContextLogicalHeightFunction &&formattingContextLogicalHeightFunction,
                FormattingContextLayoutForBlockInInlineFunction
                  &&formattingContextLayoutForBlockInInlineFunction) noexcept;

    ~LayoutState() noexcept;

    KRYS_NODISCARD Type GetType() const noexcept
    {
      return _type;
    }

    void UpdateQuirksMode(const Document &document) noexcept;

    KRYS_NODISCARD InlineContentCache &
      GetInlineContentCache(const ElementBox &formattingContextRoot) noexcept;

    BlockFormattingState &EnsureBlockFormattingState(const ElementBox &formattingContextRoot) noexcept;

    KRYS_NODISCARD BlockFormattingState &
      FormattingStateForBlockFormattingContext(const ElementBox &blockFormattingContextRoot) const noexcept;

    KRYS_NODISCARD FormattingState &
      FormattingStateForFormattingContext(const ElementBox &formattingRoot) const noexcept;

    void DestroyBlockFormattingState(const ElementBox &formattingContextRoot) noexcept;

    /// @brief Has it use the inline content that's kept on the boxes, as the primary one does.
    void UseInlineContentOfBoxes() noexcept
    {
      _boxesWithInlineContent.emplace();
    }

    void DestroyInlineContentCache(const ElementBox &formattingContextRoot) noexcept;

    KRYS_NODISCARD bool HasFormattingState(const ElementBox &formattingRoot) const noexcept;

    BoxGeometry &GeometryForRootBox() noexcept;

    BoxGeometry &EnsureGeometryForBox(const Box &layoutBox) noexcept;

    KRYS_NODISCARD const BoxGeometry &GeometryForBox(const Box &layoutBox) const noexcept;

    KRYS_NODISCARD bool HasBoxGeometry(const Box &layoutBox) const noexcept;

    /// @brief The geometry of @p inlineBox on its block container's first line, where its margins, borders
    /// and padding are its first-line style's; null if it's the one it has on every line.
    KRYS_NODISCARD BoxGeometry *FirstLineGeometryForBox(const Box &inlineBox) const noexcept;

    /// @brief Gives @p inlineBox a geometry of its own on its block container's first line, or if it's null,
    /// the one it has on every line.
    void SetFirstLineGeometryForBox(const Box &inlineBox, UniquePtr<BoxGeometry> &&geometry) noexcept;

    KRYS_NODISCARD bool InQuirksMode() const noexcept
    {
      return _quirksMode == QuirksMode::Yes;
    }

    KRYS_NODISCARD bool InLimitedQuirksMode() const noexcept
    {
      return _quirksMode == QuirksMode::Limited;
    }

    KRYS_NODISCARD bool InStandardsMode() const noexcept
    {
      return _quirksMode == QuirksMode::No;
    }

    KRYS_NODISCARD static bool IsTextShapingAcrossInlineBoxesEnabled() noexcept
    {
      return true;
    }

    KRYS_NODISCARD const ElementBox &Root() const noexcept
    {
      return *_rootContainer;
    }

    // A height constraint is primarily given by Grid Formatting Contexts since it is able to determine
    // one for grid items in many cases which drives the use of setOverridingBorderBoxLogicalHeight.
    void LayoutWithFormattingContextForBox(const ElementBox &box, Maybe<LayoutUnit> widthConstraint,
                                           Maybe<LayoutUnit> heightConstraint) const noexcept;

    KRYS_NODISCARD LayoutUnit LogicalWidthWithFormattingContextForBox(
      const ElementBox &box, layout_integration::LogicalWidthType logicalWidthType) const noexcept;

    KRYS_NODISCARD LayoutUnit LogicalHeightWithFormattingContextForBox(
      const ElementBox &box, layout_integration::LogicalHeightType logicalHeightType) const noexcept;

    void
      LayoutWithFormattingContextForBlockInInline(const ElementBox &block,
                                                  LayoutPoint blockLineLogicalTopLeft,
                                                  const InlineLayoutState &inlineLayoutState) const noexcept;

  private:
    void SetQuirksMode(QuirksMode quirksMode) noexcept
    {
      _quirksMode = quirksMode;
    }

    BoxGeometry &EnsureGeometryForBoxSlow(const Box &layoutBox) noexcept;
  };

  inline bool LayoutState::HasBoxGeometry(const Box &layoutBox) const noexcept
  {
    if (_type == Type::Primary) KRYS_LIKELY
    {
      return layoutBox._hasGeometryForPrimaryLayoutState;
    }
    return _layoutBoxToBoxGeometry.contains(&layoutBox);
  }

  inline BoxGeometry &LayoutState::EnsureGeometryForBox(const Box &layoutBox) noexcept
  {
    if (_type == Type::Primary) KRYS_LIKELY
    {
      if (layoutBox._hasGeometryForPrimaryLayoutState)
      {
        krys_debug_assert(layoutBox._primaryLayoutState.get() == this);
        return *layoutBox._cachedGeometryForPrimaryLayoutState;
      }
    }
    return EnsureGeometryForBoxSlow(layoutBox);
  }

  inline const BoxGeometry &LayoutState::GeometryForBox(const Box &layoutBox) const noexcept
  {
    if (_type == Type::Primary) KRYS_LIKELY
    {
      krys_debug_assert(layoutBox._primaryLayoutState.get() == this);
      krys_debug_assert(layoutBox._hasGeometryForPrimaryLayoutState);
      return *layoutBox._cachedGeometryForPrimaryLayoutState;
    }
    krys_debug_assert(layoutBox._primaryLayoutState.get() != this);
    krys_debug_assert(_layoutBoxToBoxGeometry.contains(&layoutBox));
    return *_layoutBoxToBoxGeometry.at(&layoutBox);
  }
}
