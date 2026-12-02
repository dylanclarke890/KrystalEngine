/*
 * Copyright (C) 2004, 2005, 2006, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005 Rob Buis <buis@kde.org>
 * Copyright (C) 2005 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2010 Dirk Schulze <krit@webkit.org>
 * Copyright (C) 2021-2023 Apple Inc. All rights reserved.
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

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffect.hpp"
#include "Krystal.Web/Graphics/Images/SourceImage.hpp"
#include "Krystal.Web/Svg/SVGPreserveAspectRatioValue.hpp"

namespace krys::web
{
  /// @brief The image filter effect: an image, or an element drawn into an image buffer.
  class FEImage final : public FilterEffect
  {
  private:
    SourceImage _sourceImage;
    RectF _sourceImageRect;
    SVGPreserveAspectRatioValue _preserveAspectRatio;

  public:
    KRYS_NODISCARD static Ref<FEImage>
      Create(SourceImage &&sourceImage, const RectF &sourceImageRect,
             const SVGPreserveAspectRatioValue &preserveAspectRatio) noexcept;

    KRYS_NODISCARD bool operator==(const FEImage &other) const noexcept;

    KRYS_NODISCARD const SourceImage &GetSourceImage() const noexcept
    {
      return _sourceImage;
    }

    void SetImageSource(SourceImage &&sourceImage) noexcept
    {
      _sourceImage = krys::move(sourceImage);
    }

    KRYS_NODISCARD RectF SourceImageRect() const noexcept
    {
      return _sourceImageRect;
    }

    KRYS_NODISCARD const SVGPreserveAspectRatioValue &PreserveAspectRatio() const noexcept
    {
      return _preserveAspectRatio;
    }

  private:
    KRYS_NODISCARD bool BuildFilterNode(FilterGraphBuilder &builder, const Filter &filter,
                                        Span<const Ref<FilterImage>> inputs, Span<const FilterInput> reads,
                                        const FilterImage &result, FilterNode &node) const noexcept override;

    FEImage(SourceImage &&sourceImage, const RectF &sourceImageRect,
            const SVGPreserveAspectRatioValue &preserveAspectRatio) noexcept;

    KRYS_NODISCARD bool operator==(const FilterEffect &other) const noexcept override
    {
      return AreEqual<FEImage>(*this, other);
    }

    KRYS_NODISCARD uint32 NumberOfEffectInputs() const noexcept override
    {
      return 0u;
    }

    // FEImage results are always in DestinationColorSpace::SRGB()
    void SetOperatingColorSpace(const DestinationColorSpace &) noexcept override
    {
    }

    KRYS_NODISCARD RectF CalculateImageRect(const Filter &filter, Span<const RectF> inputImageRects,
                                            const RectF &primitiveSubregion) const noexcept override;

    TextStream &ExternalRepresentation(TextStream &ts,
                                       FilterRepresentation representation) const noexcept final;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_FILTER_FUNCTION(FEImage)
