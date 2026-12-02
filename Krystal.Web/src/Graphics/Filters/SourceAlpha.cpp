/*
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

#include "Krystal.Web/Graphics/Filters/SourceAlpha.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"
#include "Krystal.Web/Graphics/Filters/FilterGraphBuilder.hpp"

namespace krys::web
{
  Ref<SourceAlpha> SourceAlpha::Create(const DestinationColorSpace &colorSpace) noexcept
  {
    return AdoptRef(*new SourceAlpha(colorSpace));
  }

  SourceAlpha::SourceAlpha(const DestinationColorSpace &colorSpace) noexcept
      : FilterEffect(FilterEffect::Type::SourceAlpha, colorSpace)
  {
  }

  TextStream &SourceAlpha::ExternalRepresentation(TextStream &ts, FilterRepresentation) const noexcept
  {
    ts << Indent << u8"[SourceAlpha]\n";
    return ts;
  }

  bool SourceAlpha::BuildFilterNode(FilterGraphBuilder &, const Filter &, Span<const Ref<FilterImage>>,
                                    Span<const FilterInput>, const FilterImage &,
                                    FilterNode &node) const noexcept
  {
    node.Type = FilterNode::Kind::ColourMatrix;
    node.Matrix = {0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
                   0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f};
    return true;
  }
}
