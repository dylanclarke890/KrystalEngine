/*
 * Copyright (C) 2006 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) Research In Motion Limited 2010. All rights reserved.
 * Copyright (C) 2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourcePattern.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Context/GraphicsContext.hpp"
#include "Krystal.Web/Graphics/ImageBuffers/ImageBuffer.hpp"
#include "Krystal.Web/Graphics/Images/NativeImage.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResources.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/SVGResourcesCache.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderingContext.hpp"
#include "Krystal.Web/Rendering/SVG/SVGRenderSupport.hpp"
#include "Krystal.Web/SVG/Elements/SVGPatternElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/SVGFitToViewBox.hpp"

namespace krys::web
{
  LegacyRenderSVGResourcePattern::LegacyRenderSVGResourcePattern(SVGPatternElement &element,
                                                                 css::ComputedStyle &&style) noexcept
      : LegacyRenderSVGResourceContainer(Type::LegacySVGResourcePattern, element, krys::move(style))
  {
  }

  LegacyRenderSVGResourcePattern::~LegacyRenderSVGResourcePattern() noexcept = default;

  SVGPatternElement &LegacyRenderSVGResourcePattern::PatternElement() const noexcept
  {
    return Downcast<SVGPatternElement>(LegacyRenderSVGResourceContainer::GetElement());
  }

  void LegacyRenderSVGResourcePattern::RemoveAllClientsFromCache() noexcept
  {
    _patternMap.clear();
    _shouldCollectPatternAttributes = true;
  }

  void LegacyRenderSVGResourcePattern::RemoveAllClientsFromCacheAndMarkForInvalidationIfNeeded(
    bool markForInvalidation, VisitedRenderers *visitedRenderers) noexcept
  {
    RemoveAllClientsFromCache();
    MarkAllClientsForInvalidationIfNeeded(markForInvalidation ? InvalidationMode::RepaintInvalidation
                                                              : InvalidationMode::ParentOnlyInvalidation,
                                          visitedRenderers);
  }

  void LegacyRenderSVGResourcePattern::RemoveClientFromCache(RenderElement &client) noexcept
  {
    _patternMap.erase(&client);
  }

  void LegacyRenderSVGResourcePattern::CollectPatternAttributes(
    svg::PatternAttributes &attributes) const noexcept
  {
    const LegacyRenderSVGResourcePattern *current = this;

    while (current)
    {
      current->PatternElement().CollectPatternAttributes(attributes);

      auto *resources = SVGResourcesCache::CachedResourcesForRenderer(*current);
      krys_debug_assert(!resources || !resources->LinkedResource()
                        || Is<LegacyRenderSVGResourcePattern>(*resources->LinkedResource()));
      current =
        resources ? DynamicDowncast<LegacyRenderSVGResourcePattern>(resources->LinkedResource()) : nullptr;
    }
  }

  PatternData *LegacyRenderSVGResourcePattern::BuildPattern(RenderElement &renderer,
                                                            EnumSet<RenderSVGResourceMode> resourceMode,
                                                            GraphicsContext &context) noexcept
  {
    krys_debug_assert(!_shouldCollectPatternAttributes);

    if (auto it = _patternMap.find(&renderer); it != _patternMap.end() && it->second && it->second->Pattern)
    {
      return it->second.get();
    }

    // If we couldn't determine the pattern content element root, stop here.
    if (!_attributes.PatternContentElement())
    {
      return nullptr;
    }

    // An empty viewBox disables rendering.
    if (_attributes.HasViewBox() && _attributes.ViewBox().IsEmpty())
    {
      return nullptr;
    }

    // Compute all necessary transformations to build the tile image & the pattern.
    RectF tileBoundaries;
    AffineTransform tileImageTransform;
    if (!BuildTileImageTransform(renderer, _attributes, PatternElement(), tileBoundaries, tileImageTransform))
    {
      return nullptr;
    }

    auto absoluteTransform =
      SVGRenderingContext::CalculateTransformationToOutermostCoordinateSystem(renderer);

    // Ignore 2D rotation, as it doesn't affect the size of the tile.
    SizeF tileScale(static_cast<float>(absoluteTransform.XScale()),
                    static_cast<float>(absoluteTransform.YScale()));

    // Scale the tile size to match the scale level of the patternTransform.
    tileScale.Scale(static_cast<float>(_attributes.PatternTransform().XScale()),
                    static_cast<float>(_attributes.PatternTransform().YScale()));

    // Build tile image.
    auto tileImage =
      CreateTileImage(context, tileBoundaries.Size(), tileScale, tileImageTransform, _attributes);
    if (!tileImage)
    {
      return nullptr;
    }

    auto tileImageSize = tileImage->LogicalSize();

    // Compute pattern space transformation.
    auto patternData = CreateUnique<PatternData>();
    patternData->Transform.Translate(tileBoundaries.Location());
    patternData->Transform.Scale(tileBoundaries.Size() / tileImageSize);

    AffineTransform patternTransform = _attributes.PatternTransform();
    if (!patternTransform.IsInvertible())
    {
      return nullptr;
    }

    if (!patternTransform.IsIdentity())
    {
      patternData->Transform = patternTransform * patternData->Transform;
    }

    // Account for text drawing resetting the context to non-scaled, see
    // SVGInlineTextBox::paintTextWithShadows.
    if (resourceMode.contains(RenderSVGResourceMode::ApplyToText))
    {
      auto textScale = ComputeTextPaintingScale(renderer);
      if (textScale != 1)
      {
        patternData->Transform.Scale(textScale);
      }
    }

    // Build pattern.
    Ref<ImageBuffer> tile = krys::move(tileImage);
    patternData->Pattern =
      Pattern::Create(SourceImage {krys::move(tile)}, {true, true, patternData->Transform});

    // Various calls above may trigger invalidations in some fringe cases (ImageBuffer allocation
    // failures in the SVG image cache for example). To avoid having our PatternData deleted by
    // removeAllClientsFromCacheAndMarkForInvalidation(), we only make it visible in the cache at the very
    // end.
    auto &slot = _patternMap[&renderer];
    slot = krys::move(patternData);
    return slot.get();
  }

  auto LegacyRenderSVGResourcePattern::ApplyResource(RenderElement &renderer, const css::ComputedStyle &style,
                                                     GraphicsContext *&context,
                                                     EnumSet<RenderSVGResourceMode> resourceMode) noexcept
    -> EnumSet<ApplyResult>
  {
    krys_debug_assert(context);
    krys_debug_assert(!resourceMode.empty());

    if (_shouldCollectPatternAttributes)
    {
      PatternElement().SynchronizeAllAttributes();

      _attributes = svg::PatternAttributes();
      CollectPatternAttributes(_attributes);
      _shouldCollectPatternAttributes = false;
    }

    // Spec: When the geometry of the applicable element has no width or height and objectBoundingBox is
    // specified, then the given effect (e.g. a gradient or a filter) will be ignored.
    RectF objectBoundingBox = renderer.ObjectBoundingBox();
    auto usesObjectBoundingBox =
      _attributes.PatternUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX
      || (!_attributes.HasViewBox()
          && _attributes.PatternContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX);
    if (usesObjectBoundingBox && objectBoundingBox.IsEmpty())
    {
      return {};
    }

    auto *patternData = BuildPattern(renderer, resourceMode, *context);
    if (!patternData)
    {
      return {};
    }

    // Draw pattern
    context->Save();

    if (resourceMode.contains(RenderSVGResourceMode::ApplyToFill))
    {
      context->SetAlpha(style.FillOpacity().Value.Value);
      context->SetFillPattern(ShareRef(*patternData->Pattern));
      context->SetFillRule(css::ConvertToPlatform(style.FillRule()));
    }
    else if (resourceMode.contains(RenderSVGResourceMode::ApplyToStroke))
    {
      auto pattern = ShareRef(*patternData->Pattern);
      if (style.VectorEffect() == css::computed::VectorEffect::NonScalingStroke)
      {
        // Of its own, as the fill may use the other.
        pattern =
          Pattern::Create(SourceImage {patternData->Pattern->TileImage()},
                          {true, true, TransformOnNonScalingStroke(&renderer, patternData->Transform)});
      }
      context->SetAlpha(style.StrokeOpacity().Value.Value);
      context->SetStrokePattern(krys::move(pattern));
      SVGRenderSupport::ApplyStrokeStyleToContext(*context, style, renderer);
    }

    if (resourceMode.contains(RenderSVGResourceMode::ApplyToText))
    {
      if (resourceMode.contains(RenderSVGResourceMode::ApplyToFill))
      {
        context->SetTextDrawingMode(TextDrawingMode::Fill);
      }
      else if (resourceMode.contains(RenderSVGResourceMode::ApplyToStroke))
      {
        context->SetTextDrawingMode(TextDrawingMode::Stroke);
      }
    }

    return {ApplyResult::ResourceApplied};
  }

  void LegacyRenderSVGResourcePattern::PostApplyResource(RenderElement &, GraphicsContext *&context,
                                                         EnumSet<RenderSVGResourceMode> resourceMode,
                                                         const Path *path,
                                                         const RenderElement *shape) noexcept
  {
    krys_debug_assert(context);
    krys_debug_assert(!resourceMode.empty());
    FillAndStrokePathOrShape(*context, resourceMode, path, shape);
    context->Restore();
  }

  namespace
  {
    KRYS_NODISCARD RectF CalculatePatternBoundaries(const svg::PatternAttributes &attributes,
                                                    const RectF &objectBoundingBox,
                                                    const SVGPatternElement &patternElement) noexcept
    {
      return svg::LengthContext::ResolveRectangle(&patternElement, attributes.PatternUnits(),
                                                  objectBoundingBox, attributes.X(), attributes.Y(),
                                                  attributes.Width(), attributes.Height());
    }
  }

  bool LegacyRenderSVGResourcePattern::BuildTileImageTransform(RenderElement &renderer,
                                                               const svg::PatternAttributes &attributes,
                                                               const SVGPatternElement &patternElement,
                                                               RectF &patternBoundaries,
                                                               AffineTransform &tileImageTransform) noexcept
  {
    RectF objectBoundingBox = renderer.ObjectBoundingBox();
    patternBoundaries = CalculatePatternBoundaries(attributes, objectBoundingBox, patternElement);
    if (patternBoundaries.Width() <= 0 || patternBoundaries.Height() <= 0)
    {
      return false;
    }

    // Apply viewBox/objectBoundingBox transformations.
    if (attributes.HasViewBox())
    {
      tileImageTransform =
        attributes.PreserveAspectRatio().ViewBoxTransform(attributes.ViewBox(), patternBoundaries.Size());
    }
    else if (attributes.PatternContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)
    {
      tileImageTransform.Scale(objectBoundingBox.Width(), objectBoundingBox.Height());
    }

    return true;
  }

  RefPtr<ImageBuffer> LegacyRenderSVGResourcePattern::CreateTileImage(
    GraphicsContext &context, const SizeF &size, const SizeF &scale,
    const AffineTransform &tileImageTransform, const svg::PatternAttributes &attributes) noexcept
  {
    // This is equivalent to making createImageBuffer() use roundedSizeI().
    auto roundedUnscaledImageBufferSize = [](const SizeF &size, const SizeF &scale) -> SizeF
    {
      auto scaledSize = size * scale;
      return size
             - SizeF(ExpandedSizeI(scaledSize) - RoundedSizeI(scaledSize))
                 * (scaledSize - SizeF(FlooredSizeI(scaledSize))) / scale;
    };

    auto tileSize = roundedUnscaledImageBufferSize(size, scale);

    // FIXME: Use createImageBuffer(rect, scale), delete the above calculations and fix 'tileImageTransform'
    auto tileImage = context.CreateScaledImageBuffer(tileSize, scale.ExpandedTo(context.ScaleFactor()));
    if (!tileImage)
    {
      return nullptr;
    }

    GraphicsContext &tileImageContext = tileImage->Context();

    // Apply tile image transformations.
    if (!tileImageTransform.IsIdentity())
    {
      tileImageContext.ConcatTransform(tileImageTransform);
    }

    AffineTransform contentTransformation;
    if (attributes.PatternContentUnits() == SVGUnitTypes::SVG_UNIT_TYPE_OBJECTBOUNDINGBOX)
    {
      contentTransformation = tileImageTransform;
    }

    // Draw the content into the ImageBuffer.
    Ref<const SVGPatternElement> contentElement = ShareRef(*attributes.PatternContentElement());
    for (auto *node = contentElement->FirstChild(); node; node = node->NextSibling())
    {
      auto *child = DynamicDowncast<SVGElement>(*node);
      if (!child || !child->Renderer())
      {
        continue;
      }
      if (child->Renderer()->NeedsLayout())
      {
        return nullptr;
      }
      SVGRenderingContext::RenderSubtreeToContext(tileImageContext, *child->Renderer(),
                                                  contentTransformation);
    }

    return tileImage;
  }
}
