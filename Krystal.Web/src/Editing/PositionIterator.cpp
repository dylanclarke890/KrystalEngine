/*
 * Copyright (C) 2007-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Editing/PositionIterator.hpp"
#include "Krystal.Web/Css/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Dom/Traversal/TreeTraversal.hpp"
#include "Krystal.Web/Editing/Editing.hpp"
#include "Krystal.Web/Html/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/Html/Elements/HTMLHtmlElement.hpp"
#include "Krystal.Web/Rendering/Grid/RenderGrid.hpp"
#include "Krystal.Web/Rendering/RenderBlockFlow.hpp"
#include "Krystal.Web/Rendering/RenderFlexibleBox.hpp"
#include "Krystal.Web/Rendering/RenderText.hpp"

namespace krys::web
{
  PositionIterator::PositionIterator(const Position &position) noexcept
      : _anchorNode(ShareRefPtr(position.AnchorNode())),
        _nodeAfterPositionInAnchor(ShareRefPtr(dom::TreeTraversal::ChildAt(
          *_anchorNode, static_cast<uint32>(position.DeprecatedEditingOffset())))),
        _offsetInAnchor(_nodeAfterPositionInAnchor ? 0 : position.DeprecatedEditingOffset())
  {
  }

  PositionIterator::operator Position() const noexcept
  {
    auto *anchorNode = GetNode();
    if (_nodeAfterPositionInAnchor)
    {
      krys_debug_assert(_nodeAfterPositionInAnchor->ParentNode() == anchorNode);
      // FIXME: This check is inadaquete because any ancestor could be ignored by editing
      if (PositionBeforeOrAfterNodeIsCandidate(*anchorNode))
      {
        return PositionBeforeNode(anchorNode);
      }
      return PositionInParentBeforeNode(_nodeAfterPositionInAnchor.get());
    }
    if (PositionBeforeOrAfterNodeIsCandidate(*anchorNode))
    {
      return AtStartOfNode() ? PositionBeforeNode(anchorNode) : PositionAfterNode(anchorNode);
    }
    if (anchorNode->HasChildNodes())
    {
      return LastPositionInOrAfterNode(anchorNode);
    }
    return CreateDeprecatedLegacyPosition(ShareRefPtr(anchorNode), static_cast<uint32>(_offsetInAnchor));
  }

  void PositionIterator::Increment() noexcept
  {
    if (!_anchorNode)
    {
      return;
    }

    if (_nodeAfterPositionInAnchor)
    {
      _anchorNode = _nodeAfterPositionInAnchor;
      _nodeAfterPositionInAnchor = ShareRefPtr(_anchorNode->FirstChild());
      _offsetInAnchor = 0;
      return;
    }

    auto *anchorNode = GetNode();
    if (anchorNode->Renderer() && !anchorNode->HasChildNodes()
        && _offsetInAnchor < LastOffsetForEditing(*anchorNode))
    {
      _offsetInAnchor = Position::UncheckedNextOffset(anchorNode, static_cast<uint32>(_offsetInAnchor));
    }
    else
    {
      _nodeAfterPositionInAnchor = _anchorNode;
      _anchorNode = ShareRefPtr<Node>(_nodeAfterPositionInAnchor->ParentNode());
      _nodeAfterPositionInAnchor = ShareRefPtr(_nodeAfterPositionInAnchor->NextSibling());
      _offsetInAnchor = 0;
    }
  }

  void PositionIterator::Decrement() noexcept
  {
    if (!_anchorNode)
    {
      return;
    }

    if (_nodeAfterPositionInAnchor)
    {
      _anchorNode = ShareRefPtr(_nodeAfterPositionInAnchor->PreviousSibling());
      if (auto *anchorNode = GetNode())
      {
        _nodeAfterPositionInAnchor = nullptr;
        _offsetInAnchor = anchorNode->HasChildNodes() ? 0 : LastOffsetForEditing(*anchorNode);
      }
      else
      {
        _nodeAfterPositionInAnchor = ShareRefPtr<Node>(_nodeAfterPositionInAnchor->ParentNode());
        _anchorNode = ShareRefPtr<Node>(_nodeAfterPositionInAnchor->ParentNode());
        _offsetInAnchor = 0;
      }
      return;
    }

    if (_anchorNode->HasChildNodes())
    {
      _anchorNode = ShareRefPtr(_anchorNode->LastChild());
      _offsetInAnchor = _anchorNode->HasChildNodes() ? 0 : LastOffsetForEditing(*_anchorNode);
    }
    else
    {
      if (_offsetInAnchor && _anchorNode->Renderer())
      {
        _offsetInAnchor =
          Position::UncheckedPreviousOffset(_anchorNode.get(), static_cast<uint32>(_offsetInAnchor));
      }
      else
      {
        _nodeAfterPositionInAnchor = _anchorNode;
        _anchorNode = ShareRefPtr<Node>(_anchorNode->ParentNode());
      }
    }
  }

  bool PositionIterator::AtStart() const noexcept
  {
    if (!_anchorNode)
    {
      return true;
    }
    if (_anchorNode->ParentNode())
    {
      return false;
    }
    return (!_anchorNode->HasChildNodes() && !_offsetInAnchor)
           || (_nodeAfterPositionInAnchor && !_nodeAfterPositionInAnchor->PreviousSibling());
  }

  bool PositionIterator::AtEnd() const noexcept
  {
    auto *anchorNode = GetNode();
    if (!anchorNode)
    {
      return true;
    }
    if (_nodeAfterPositionInAnchor)
    {
      return false;
    }
    return !anchorNode->ParentNode()
           && (anchorNode->HasChildNodes() || _offsetInAnchor >= LastOffsetForEditing(*anchorNode));
  }

  bool PositionIterator::AtStartOfNode() const noexcept
  {
    if (!_anchorNode)
    {
      return true;
    }
    if (!_nodeAfterPositionInAnchor)
    {
      return !_anchorNode->HasChildNodes() && !_offsetInAnchor;
    }
    return !_nodeAfterPositionInAnchor->PreviousSibling();
  }

  bool PositionIterator::AtEndOfNode() const noexcept
  {
    auto *anchorNode = GetNode();
    if (!anchorNode)
    {
      return true;
    }
    if (_nodeAfterPositionInAnchor)
    {
      return false;
    }
    return anchorNode->HasChildNodes() || _offsetInAnchor >= LastOffsetForEditing(*anchorNode);
  }

  // This function should be kept in sync with Position::IsCandidate().
  bool PositionIterator::IsCandidate() const noexcept
  {
    auto *anchorNode = GetNode();
    if (!anchorNode)
    {
      return false;
    }

    auto *renderer = anchorNode->Renderer();
    if (!renderer)
    {
      return false;
    }

    if (renderer->Style().Visibility() != css::computed::Visibility::Visible)
    {
      return false;
    }

    if (renderer->IsBR())
    {
      return Position(*this).IsCandidate();
    }

    if (auto *renderText = DynamicDowncast<RenderText>(*renderer))
    {
      return !Position::NodeIsUserSelectNone(anchorNode)
             && renderText->ContainsCaretOffset(static_cast<uint32>(_offsetInAnchor));
    }

    if (PositionBeforeOrAfterNodeIsCandidate(*anchorNode))
    {
      return (AtStartOfNode() || AtEndOfNode()) && !Position::NodeIsUserSelectNone(anchorNode->ParentNode());
    }

    if (Is<HTMLHtmlElement>(*anchorNode))
    {
      return false;
    }

    if (auto *block = DynamicDowncast<RenderBlock>(*renderer))
    {
      if (Is<RenderBlockFlow>(*block) || Is<RenderGrid>(*block) || Is<RenderFlexibleBox>(*block))
      {
        if (block->LogicalHeight() || Is<HTMLBodyElement>(*anchorNode) || anchorNode->IsRootEditableElement())
        {
          if (!Position::HasRenderedNonAnonymousDescendantsWithHeight(*block))
          {
            return AtStartOfNode() && !Position::NodeIsUserSelectNone(anchorNode);
          }
          return anchorNode->HasEditableStyle() && !Position::NodeIsUserSelectNone(anchorNode)
                 && Position(*this).AtEditingBoundary();
        }
        return false;
      }
    }

    return anchorNode->HasEditableStyle() && !Position::NodeIsUserSelectNone(anchorNode)
           && Position(*this).AtEditingBoundary();
  }
}
