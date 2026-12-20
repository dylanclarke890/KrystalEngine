/*
 * Copyright (C) 2006 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2008 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2008 Dirk Schulze <krit@webkit.org>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2022-2025 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceGradient.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"

namespace krys::web
{
  LegacyRenderSVGResourceGradient::LegacyRenderSVGResourceGradient(Type type, SVGGradientElement &node,
                                                                   css::ComputedStyle &&style) noexcept
      : LegacyRenderSVGResourceContainer(type, node, krys::move(style))
  {
  }

  LegacyRenderSVGResourceGradient::~LegacyRenderSVGResourceGradient() noexcept = default;

  void LegacyRenderSVGResourceGradient::RemoveAllClientsFromCache() noexcept
  {
    _gradientMap.clear();
    _shouldCollectGradientAttributes = true;
  }

  void LegacyRenderSVGResourceGradient::RemoveAllClientsFromCacheAndMarkForInvalidationIfNeeded(
    bool markForInvalidation, VisitedRenderers *visitedRenderers) noexcept
  {
    RemoveAllClientsFromCache();
    MarkAllClientsForInvalidationIfNeeded(markForInvalidation ? InvalidationMode::RepaintInvalidation
                                                              : InvalidationMode::ParentOnlyInvalidation,
                                          visitedRenderers);
  }

  void LegacyRenderSVGResourceGradient::RemoveClientFromCache(RenderElement &client) noexcept
  {
    _gradientMap.erase(&client);
  }

  GradientData::Inputs
    LegacyRenderSVGResourceGradient::ComputeInputs(RenderElement &renderer,
                                                   EnumSet<RenderSVGResourceMode> resourceMode) noexcept
  {
    Maybe<RectF> objectBoundingBox;
    if (GradientUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)
    {
      objectBoundingBox = renderer.ObjectBoundingBox();
    }

    float textPaintingScale = 1;
    if (resourceMode.contains(RenderSVGResourceMode::ApplyToText))
    {
      textPaintingScale = ComputeTextPaintingScale(renderer);
    }

    return {objectBoundingBox, textPaintingScale};
  }

  GradientData *LegacyRenderSVGResourceGradient::GradientDataForRenderer(
    RenderElement &renderer, EnumSet<RenderSVGResourceMode> resourceMode) noexcept
  {
    // Be sure to synchronize all SVG properties on the gradientElement _before_ processing any further.
    // Otherwhise the call to collectGradientAttributes() in createTileImage(), may cause the SVG DOM property
    // synchronization to kick in, which causes removeAllClientsFromCacheAndMarkForInvalidation() to be
    // called, which in turn deletes our GradientData object! Leaving out the line below will cause
    // svg/dynamic-updates/SVG*GradientElement-svgdom* to crash.
    if (_shouldCollectGradientAttributes)
    {
      GradientElement().SynchronizeAllAttributes();
      if (!CollectGradientAttributes())
      {
        return nullptr;
      }

      _shouldCollectGradientAttributes = false;
    }

    // Spec: When the geometry of the applicable element has no width or height and objectBoundingBox is
    // specified, then the given effect (e.g. a gradient or a filter) will be ignored.
    auto inputs = ComputeInputs(renderer, resourceMode);
    if (inputs.ObjectBoundingBox && inputs.ObjectBoundingBox->IsEmpty())
    {
      return nullptr;
    }

    auto &slot = _gradientMap[&renderer];
    if (!slot)
    {
      slot = CreateUnique<GradientData>();
    }
    auto &gradientData = *slot;

    if (!GradientTransform().IsInvertible())
    {
      return nullptr;
    }

    if (gradientData.Invalidate(inputs))
    {
      gradientData.Gradient = BuildGradient();
      krys_debug_assert(gradientData.UserspaceTransform.IsIdentity());

      // CG platforms will handle the gradient space transform for text after applying the
      // resource, so don't apply it here. For non-CG platforms, we want the text bounding
      // box applied to the gradient space transform now, so the gradient shader can use it.
      if (gradientData.GradientInputs.ObjectBoundingBox)
      {
        gradientData.UserspaceTransform.Translate(gradientData.GradientInputs.ObjectBoundingBox->Location());
        gradientData.UserspaceTransform.Scale(gradientData.GradientInputs.ObjectBoundingBox->Size());
      }

      gradientData.UserspaceTransform *= GradientTransform();

      // Depending on font scaling factor, we may need to rescale the gradient here since
      // text painting removes the scale factor from the context.
      if (gradientData.GradientInputs.TextPaintingScale != 1)
      {
        gradientData.UserspaceTransform.Scale(gradientData.GradientInputs.TextPaintingScale);
      }
    }

    return &gradientData;
  }

  namespace
  {
    void ApplyGradientResource(RenderElement &renderer, const css::ComputedStyle &style,
                               GraphicsContext &context, const GradientData &gradientData,
                               EnumSet<RenderSVGResourceMode> resourceMode) noexcept
    {
      if (resourceMode.contains(RenderSVGResourceMode::ApplyToText))
      {
        context.SetTextDrawingMode(resourceMode.contains(RenderSVGResourceMode::ApplyToFill)
                                     ? TextDrawingMode::Fill
                                     : TextDrawingMode::Stroke);
      }

      auto userspaceTransform = gradientData.UserspaceTransform;

      if (resourceMode.contains(RenderSVGResourceMode::ApplyToFill))
      {
        context.SetAlpha(style.FillOpacity().Value.Value);
        context.SetFillGradient(ShareRef(*gradientData.Gradient), userspaceTransform);
        context.SetFillRule(css::ConvertToPlatform(style.FillRule()));
      }
      else if (resourceMode.contains(RenderSVGResourceMode::ApplyToStroke))
      {
        if (style.VectorEffect() == css::computed::VectorEffect::NonScalingStroke)
        {
          userspaceTransform = LegacyRenderSVGResourceContainer::TransformOnNonScalingStroke(
            &renderer, gradientData.UserspaceTransform);
        }
        context.SetAlpha(style.StrokeOpacity().Value.Value);
        context.SetStrokeGradient(ShareRef(*gradientData.Gradient), userspaceTransform);
        SVGRenderSupport::ApplyStrokeStyleToContext(context, style, renderer);
      }
    }

    class PathOrShapeGradientApplier final : public GradientApplier
    {
      KRYS_NON_COPY_MOVABLE(PathOrShapeGradientApplier);

    public:
      PathOrShapeGradientApplier() noexcept = default;

    private:
      bool ApplyResource(RenderElement &renderer, const css::ComputedStyle &style, GraphicsContext *&context,
                         const GradientData &gradientData,
                         EnumSet<RenderSVGResourceMode> resourceMode) noexcept final
      {
        context->Save();
        ApplyGradientResource(renderer, style, *context, gradientData, resourceMode);
        return true;
      }

      void PostApplyResource(RenderElement &, GraphicsContext *&context, const GradientData &,
                             SVGUnitTypes::SVGUnitType, const AffineTransform &,
                             EnumSet<RenderSVGResourceMode> resourceMode, const Path *path,
                             const RenderElement *shape) noexcept final
      {
        LegacyRenderSVGResource::FillAndStrokePathOrShape(*context, resourceMode, path, shape);
        context->Restore();
      }
    };
  }

  auto LegacyRenderSVGResourceGradient::ApplyResource(RenderElement &renderer,
                                                      const css::ComputedStyle &style,
                                                      GraphicsContext *&context,
                                                      EnumSet<RenderSVGResourceMode> resourceMode) noexcept
    -> EnumSet<ApplyResult>
  {
    krys_debug_assert(context);
    krys_debug_assert(!resourceMode.empty());

    auto *gradientData = GradientDataForRenderer(renderer, resourceMode);
    if (!gradientData)
    {
      return {};
    }

    if (!_gradientApplier)
    {
      _gradientApplier = CreateUnique<PathOrShapeGradientApplier>();
    }

    if (!_gradientApplier->ApplyResource(renderer, style, context, *gradientData, resourceMode))
    {
      _gradientApplier = nullptr;
      return {};
    }

    return {ApplyResult::ResourceApplied};
  }

  void LegacyRenderSVGResourceGradient::PostApplyResource(RenderElement &renderer, GraphicsContext *&context,
                                                          EnumSet<RenderSVGResourceMode> resourceMode,
                                                          const Path *path,
                                                          const RenderElement *shape) noexcept
  {
    krys_debug_assert(context);
    krys_debug_assert(!resourceMode.empty());

    if (!_gradientApplier)
    {
      return;
    }

    if (auto gradientData = _gradientMap.find(&renderer); gradientData != _gradientMap.end())
    {
      _gradientApplier->PostApplyResource(renderer, context, *gradientData->second, GradientUnits(),
                                          GradientTransform(), resourceMode, path, shape);
    }

    _gradientApplier = nullptr;
  }

  GradientSpreadMethod
    LegacyRenderSVGResourceGradient::PlatformSpreadMethodFromSVGType(svg::SpreadMethod method) noexcept
  {
    switch (method)
    {
      case svg::SpreadMethod::Unknown:
      case svg::SpreadMethod::Pad:
      {
        return GradientSpreadMethod::Pad;
      }
      case svg::SpreadMethod::Reflect:
      {
        return GradientSpreadMethod::Reflect;
      }
      case svg::SpreadMethod::Repeat:
      {
        return GradientSpreadMethod::Repeat;
      }
    }

    krys_debug_assert(false);
    return GradientSpreadMethod::Pad;
  }
}
