/*
 * Copyright (C) 2008 Alex Mathews <possessedpenguinbob@gmail.com>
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

#include "Krystal.Web/Graphics/Filters/FETile.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Web/Graphics/Filters/Filter.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"
#include "Krystal.Web/Graphics/Filters/FilterImage.hpp"

namespace krys::web
{
  Ref<FETile> FETile::Create(const DestinationColorSpace &colorSpace) noexcept
  {
    return AdoptRef(*new FETile(colorSpace));
  }

  FETile::FETile(const DestinationColorSpace &colorSpace) noexcept
      : FilterEffect(FilterEffect::Type::FETile, colorSpace)
  {
  }

  RectF FETile::CalculateImageRect(const Filter &filter, Span<const RectF>,
                                   const RectF &primitiveSubregion) const noexcept
  {
    return filter.MaxEffectRect(primitiveSubregion);
  }

  bool FETile::ResultIsAlphaImage(Span<const Ref<FilterImage>> inputs) const noexcept
  {
    return inputs[0]->IsAlphaImage();
  }

  TextStream &FETile::ExternalRepresentation(TextStream &ts,
                                             FilterRepresentation representation) const noexcept
  {
    ts << Indent << u8"[feTile";
    FilterEffect::ExternalRepresentation(ts, representation);
    ts << u8"]\n";
    return ts;
  }

  bool FETile::BuildFilterNode(FilterGraphBuilder &, const Filter &filter,
                               Span<const Ref<FilterImage>> inputs, Span<const FilterInput>,
                               const FilterImage &, FilterNode &node) const noexcept
  {
    if (inputs.empty())
    {
      return false;
    }
    auto tileRect = inputs[0]->MaxEffectRect(filter);
    tileRect.Scale(filter.FilterScale());
    node.Type = FilterNode::Kind::Tile;
    node.TileRect = FilterGraphBuilder::Region(EnclosingRectI(tileRect));
    return true;
  }
}
