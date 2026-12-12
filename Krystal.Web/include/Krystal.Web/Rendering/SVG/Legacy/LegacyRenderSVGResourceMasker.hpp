/*
 * Copyright (C) Research In Motion Limited 2009-2010. All rights reserved.
 * Copyright (C) 2023 Apple Inc. All rights reserved.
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

#pragma once

#include "Krystal.Colour/DestinationColourSpace.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Web/Graphics/Images/ImagePaintingOptions.hpp"
#include "Krystal.Web/Rendering/SVG/Legacy/LegacyRenderSVGResourceContainer.hpp"
#include "Krystal.Web/Svg/SVGUnitTypes.hpp"
#include <array>

namespace krys::web
{
  class ImageBuffer;
  class SVGMaskElement;

  /// @brief The mask image a mask drew for one client.
  struct MaskerData
  {
    RefPtr<ImageBuffer> MaskImage;
  };

  /// @brief The renderer of a `<mask>`: draws its children into a mask image its clients are clipped to.
  class LegacyRenderSVGResourceMasker final : public LegacyRenderSVGResourceContainer
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(LegacyRenderSVGResourceMasker);

  private:
    std::array<RectF, 2> _maskContentBoundaries;
    HashMap<const RenderObject *, UniquePtr<MaskerData>> _masker;

  public:
    LegacyRenderSVGResourceMasker(SVGMaskElement &, css::ComputedStyle &&) noexcept;

    ~LegacyRenderSVGResourceMasker() noexcept override;

    KRYS_NODISCARD SVGMaskElement &MaskElement() const noexcept;

    void RemoveAllClientsFromCache() noexcept override;

    void RemoveClientFromCache(RenderElement &) noexcept override;

    EnumSet<ApplyResult> ApplyResource(RenderElement &, const css::ComputedStyle &, GraphicsContext *&,
                                       EnumSet<RenderSVGResourceMode>) noexcept override;

    bool DrawContentIntoContext(GraphicsContext &, const RectF &objectBoundingBox) noexcept;

    bool DrawContentIntoContext(GraphicsContext &, const RectF &destinationRect, const RectF &sourceRect,
                                ImagePaintingOptions) noexcept;

    KRYS_NODISCARD RectF ResourceBoundingBox(const RenderObject &, RepaintRectCalculation) noexcept override;

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType MaskUnits() const noexcept;

    KRYS_NODISCARD SVGUnitTypes::SVGUnitType MaskContentUnits() const noexcept;

    KRYS_NODISCARD RenderSVGResourceType ResourceType() const noexcept override
    {
      return RenderSVGResourceType::MaskerResourceType;
    }

    void GetElement() const = delete;

  private:
    KRYS_NODISCARD utf8_stringview RenderName() const noexcept override
    {
      return u8"RenderSVGResourceMasker";
    }

    KRYS_NODISCARD bool DrawContentIntoMaskImage(MaskerData *, DestinationColourSpace,
                                                 RenderObject *) noexcept;

    void CalculateMaskContentRepaintRect(RepaintRectCalculation) noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::LegacyRenderSVGResourceMasker)
  KRYS_NODISCARD static bool IsType(const krys::web::RenderObject &renderer) noexcept
  {
    return renderer.IsLegacyRenderSVGResourceMasker();
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END()
