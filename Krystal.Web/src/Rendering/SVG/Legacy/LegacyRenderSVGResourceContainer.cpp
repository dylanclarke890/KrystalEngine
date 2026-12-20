/*
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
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
 */

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceContainer.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Web/Page/FrameView.hpp"
#include "Krystal.Web/Page/FrameViewLayoutContext.hpp"
#include "Krystal.Web/Rendering/Layers/RenderLayer.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGRoot.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderingContext.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/SVG/Elements/SVGGraphicsElement.hpp"

namespace krys::web
{
  LegacyRenderSVGResourceContainer::LegacyRenderSVGResourceContainer(Type type, SVGElement &element,
                                                                     css::ComputedStyle &&style) noexcept
      : LegacyRenderSVGHiddenContainer(type, element, krys::move(style),
                                       SVGModelObjectFlag::IsResourceContainer),
        _id(DOMStringAtom(element.Id()))
  {
  }

  LegacyRenderSVGResourceContainer::~LegacyRenderSVGResourceContainer() noexcept = default;

  void LegacyRenderSVGResourceContainer::Layout() noexcept
  {
    // Invalidate all resources if our layout changed.
    if (SelfNeedsClientInvalidation())
    {
      LegacyRenderSVGRoot::AddResourceForClientInvalidation(this);
    }

    LegacyRenderSVGHiddenContainer::Layout();
  }

  void LegacyRenderSVGResourceContainer::WillBeDestroyed() noexcept
  {
    SVGResourcesCache::ResourceDestroyed(*this);

    if (_registered)
    {
      GetElement().TreeScopeForSVGReferences().RemoveSVGResource(_id);
      _registered = false;
    }

    LegacyRenderSVGHiddenContainer::WillBeDestroyed();
  }

  void LegacyRenderSVGResourceContainer::StyleDidChange(css::StyleDifference diff,
                                                        const css::ComputedStyle *oldStyle) noexcept
  {
    LegacyRenderSVGHiddenContainer::StyleDidChange(diff, oldStyle);

    if (!_registered)
    {
      _registered = true;
      RegisterResource();
    }
  }

  void LegacyRenderSVGResourceContainer::IdChanged() noexcept
  {
    // Invalidate all our current clients.
    RemoveAllClientsFromCacheAndMarkForInvalidation();

    // Remove old id, that is guaranteed to be present in cache.
    auto &treeScope = GetElement().TreeScopeForSVGReferences();
    treeScope.RemoveSVGResource(_id);
    _id = DOMStringAtom(GetElement().Id());

    RegisterResource();
  }

  void LegacyRenderSVGResourceContainer::RemoveClientFromCacheAndMarkForInvalidation(
    RenderElement &client, bool markForInvalidation) noexcept
  {
    RemoveClientFromCache(client);
    MarkClientForInvalidation(client, markForInvalidation ? InvalidationMode::BoundariesInvalidation
                                                          : InvalidationMode::ParentOnlyInvalidation);
  }

  void LegacyRenderSVGResourceContainer::RemoveAllClientsFromCacheAndMarkForInvalidationIfNeeded(
    bool markForInvalidation, VisitedRenderers *visitedRenderers) noexcept
  {
    RemoveAllClientsFromCache();
    MarkAllClientsForInvalidationIfNeeded(markForInvalidation
                                            ? InvalidationMode::LayoutAndBoundariesInvalidation
                                            : InvalidationMode::ParentOnlyInvalidation,
                                          visitedRenderers);
  }

  void LegacyRenderSVGResourceContainer::MarkAllClientsForRepaint() noexcept
  {
    MarkAllClientsForInvalidation(InvalidationMode::RepaintInvalidation);
  }

  void LegacyRenderSVGResourceContainer::MarkAllClientsForInvalidation(InvalidationMode mode) noexcept
  {
    VisitedRenderers visitedRenderers;
    MarkAllClientsForInvalidationIfNeeded(mode, &visitedRenderers);
  }

  void LegacyRenderSVGResourceContainer::MarkAllClientsForInvalidationIfNeeded(
    InvalidationMode mode, VisitedRenderers *visitedRenderers) noexcept
  {
    // FIXME: Style invalidation should either be a pre-layout task or this function
    // should never get called while in layout. See webkit.org/b/208903.
    if ((_clients.empty() && _clientLayers.empty()) || _isInvalidating)
    {
      return;
    }

    SetForScope isInvalidating(_isInvalidating, true);

    bool needsLayout = mode == InvalidationMode::LayoutAndBoundariesInvalidation;
    bool markForInvalidation = mode != InvalidationMode::ParentOnlyInvalidation;
    auto *root = SVGRenderSupport::FindTreeRootObject(*this);

    // Clients may leave the set while it's walked.
    auto clients = List<RenderElement *>(_clients.begin(), _clients.end());
    for (auto *client : clients)
    {
      if (!_clients.contains(client))
      {
        continue;
      }

      // We should not mark any client outside the current root for invalidation
      if (root != SVGRenderSupport::FindTreeRootObject(*client))
      {
        continue;
      }

      if (auto *container = DynamicDowncast<LegacyRenderSVGResourceContainer>(*client))
      {
        container->RemoveAllClientsFromCacheAndMarkForInvalidationIfNeeded(markForInvalidation,
                                                                           visitedRenderers);
        continue;
      }

      if (markForInvalidation)
      {
        MarkClientForInvalidation(*client, mode);
      }

      LegacyRenderSVGResource::MarkForLayoutAndParentResourceInvalidationIfNeeded(*client, needsLayout,
                                                                                  visitedRenderers);
    }

    MarkAllClientLayersForInvalidation();
  }

  void LegacyRenderSVGResourceContainer::MarkAllClientLayersForInvalidation() noexcept
  {
    if (_clientLayers.empty())
    {
      return;
    }

    auto &document = (*_clientLayers.begin())->Renderer().GetDocument();
    if (!document.View() || document.RenderTreeBeingDestroyed())
    {
      return;
    }

    auto inLayout = document.View()->LayoutContext().IsInLayout();
    for (auto *clientLayer : _clientLayers)
    {
      // FIXME: We should not get here while in layout. See webkit.org/b/208903.
      // Repaint should also be triggered through some other means.
      if (inLayout)
      {
        clientLayer->Renderer().Repaint();
        continue;
      }
      if (auto *enclosingElement = clientLayer->EnclosingElement())
      {
        enclosingElement->InvalidateStyleAndLayerComposition();
      }
      clientLayer->Renderer().Repaint();
    }
  }

  void LegacyRenderSVGResourceContainer::AddClientRenderLayer(RenderLayer &client) noexcept
  {
    _clientLayers.insert(&client);
  }

  void LegacyRenderSVGResourceContainer::RemoveClientRenderLayer(RenderLayer &client) noexcept
  {
    _clientLayers.erase(&client);
  }

  void LegacyRenderSVGResourceContainer::MarkClientForInvalidation(RenderObject &client,
                                                                   InvalidationMode mode) noexcept
  {
    switch (mode)
    {
      case InvalidationMode::LayoutAndBoundariesInvalidation:
      case InvalidationMode::BoundariesInvalidation:
      {
        client.InvalidateCachedBoundaries();
        break;
      }
      case InvalidationMode::RepaintInvalidation:
      {
        if (!client.RenderTreeBeingDestroyed())
        {
          client.Repaint();
        }
        break;
      }
      case InvalidationMode::ParentOnlyInvalidation:
      {
        break;
      }
    }
  }

  void LegacyRenderSVGResourceContainer::AddClient(RenderElement &client) noexcept
  {
    _clients.insert(&client);
  }

  void LegacyRenderSVGResourceContainer::RemoveClient(RenderElement &client) noexcept
  {
    RemoveClientFromCacheAndMarkForInvalidation(client, false);
    _clients.erase(&client);
  }

  void LegacyRenderSVGResourceContainer::RegisterResource() noexcept
  {
    auto &treeScope = GetElement().TreeScopeForSVGReferences();
    if (!treeScope.IsIdOfPendingSVGResource(_id))
    {
      treeScope.AddSVGResource(_id, *this);
      return;
    }

    auto elements = treeScope.RemovePendingSVGResource(_id);

    treeScope.AddSVGResource(_id, *this);

    // Update cached resources of pending clients.
    for (auto &weakClient : elements)
    {
      RefPtr<SVGElement> client = ShareRefPtr(weakClient.get());
      if (!client)
      {
        continue;
      }
      krys_debug_assert(client->HasPendingResources());
      treeScope.ClearHasPendingSVGResourcesIfPossible(*client);
      auto *renderer = client->Renderer();
      if (!renderer)
      {
        continue;
      }
      SVGResourcesCache::ClientStyleChanged(*renderer, css::StyleDifferenceResult::Layout, nullptr,
                                            renderer->Style());
      renderer->SetNeedsLayout();
    }
  }

  float LegacyRenderSVGResourceContainer::ComputeTextPaintingScale(const RenderElement &renderer) noexcept
  {
    // This method should only be called for RenderObjects that deal with text rendering. Cmp.
    // RenderObject.h's is*() methods.
    krys_debug_assert(renderer.IsRenderSVGText() || renderer.IsRenderSVGTextPath()
                      || renderer.IsRenderSVGInline());

    // In text drawing, the scaling part of the graphics context's transform is removed, compare
    // SVGInlineTextBox::paintTextWithShadows. So, we use that scaling factor here, too, and then push it down
    // to pattern or gradient space in order to keep the pattern or gradient correctly scaled.
    return SVGRenderingContext::CalculateScreenFontSizeScalingFactor(renderer);
  }

  // FIXME: This does not belong here.
  AffineTransform LegacyRenderSVGResourceContainer::TransformOnNonScalingStroke(
    RenderObject *object, const AffineTransform &resourceTransform) noexcept
  {
    if (!object->IsLegacyRenderSVGShape())
    {
      return resourceTransform;
    }

    RefPtr<SVGGraphicsElement> element =
      ShareRefPtr(&Downcast<SVGGraphicsElement>(Downcast<SVGElement>(*object->GetNode())));
    AffineTransform transform = element->GetScreenCTM(SVGGraphicsElement::DisallowStyleUpdate);
    transform *= resourceTransform;
    return transform;
  }
}
