/*
 * Copyright (C) 2004, 2005, 2006, 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005 Rob Buis <buis@kde.org>
 * Copyright (C) 2005 Eric Seidel <eric@webkit.org>
 * Copyright (C) 2009 Dirk Schulze <krit@webkit.org>
 * Copyright (C) 2021-2022 Apple Inc. All rights reserved.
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

#include "Krystal.Web/Graphics/Filters/FEFlood.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Colour/ColourSerialisation.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Web/Graphics/Filters/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"

namespace krys::web
{
  Ref<FEFlood> FEFlood::Create(const Colour &floodColor, float floodOpacity,
                               const DestinationColorSpace &colorSpace) noexcept
  {
    return AdoptRef(*new FEFlood(floodColor, floodOpacity, colorSpace));
  }

  FEFlood::FEFlood(Colour floodColor, float floodOpacity, const DestinationColorSpace &colorSpace) noexcept
      : FilterEffect(FilterEffect::Type::FEFlood, colorSpace), _floodColor(krys::move(floodColor)),
        _floodOpacity(floodOpacity)
  {
  }

  bool FEFlood::operator==(const FEFlood &other) const noexcept
  {
    return FilterEffect::operator==(other) && _floodColor == other._floodColor
           && _floodOpacity == other._floodOpacity;
  }

  bool FEFlood::SetFloodColor(const Colour &color) noexcept
  {
    if (_floodColor == color)
    {
      return false;
    }
    _floodColor = color;
    return true;
  }

  bool FEFlood::SetFloodOpacity(float floodOpacity) noexcept
  {
    if (_floodOpacity == floodOpacity)
    {
      return false;
    }
    _floodOpacity = floodOpacity;
    return true;
  }

  RectF FEFlood::CalculateImageRect(const Filter &filter, Span<const RectF>,
                                    const RectF &primitiveSubregion) const noexcept
  {
    return filter.MaxEffectRect(primitiveSubregion);
  }

  TextStream &FEFlood::ExternalRepresentation(TextStream &ts,
                                              FilterRepresentation representation) const noexcept
  {
    ts << Indent << u8"[feFlood";
    FilterEffect::ExternalRepresentation(ts, representation);
    ts << u8" flood-color=\"" << SerialisationForRenderTreeAsText(FloodColor()) << u8'"';
    ts << u8" flood-opacity=\"" << FloodOpacity() << u8'"';
    ts << u8"]\n";
    return ts;
  }

  bool FEFlood::BuildFilterNode(FilterGraphBuilder &, const Filter &, Span<const Ref<FilterImage>>,
                                Span<const FilterInput>, const FilterImage &result,
                                FilterNode &node) const noexcept
  {
    auto colour = FilterGraphBuilder::ComponentsOf(FloodColor(), result.ColorSpace());
    colour[3] *= std::clamp(FloodOpacity(), 0.f, 1.f);
    node.Type = FilterNode::Kind::Flood;
    node.Colour = {colour[0] * colour[3], colour[1] * colour[3], colour[2] * colour[3], colour[3]};
    return true;
  }
}
