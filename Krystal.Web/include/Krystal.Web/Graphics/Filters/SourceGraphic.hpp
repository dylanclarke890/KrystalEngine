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

#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Web/Graphics/Filters/FilterEffect.hpp"

namespace krys::web
{
  /// @brief A filter's input: what's drawn, as it is.
  class SourceGraphic final : public FilterEffect
  {
  public:
    KRYS_NODISCARD static Ref<SourceGraphic> Create() noexcept;

    KRYS_NODISCARD static utf8_stringview EffectName() noexcept
    {
      return FilterEffect::SourceGraphicName();
    }

  private:
    KRYS_NODISCARD bool BuildFilterNode(FilterGraphBuilder &builder, const Filter &filter,
                                        Span<const Ref<FilterImage>> inputs, Span<const FilterInput> reads,
                                        const FilterImage &result, FilterNode &node) const noexcept override;

    SourceGraphic() noexcept;

    KRYS_NODISCARD uint32 NumberOfEffectInputs() const noexcept override
    {
      return 0u;
    }

    KRYS_NODISCARD EnumSet<FilterRenderingMode> SupportedFilterRenderingModes(
      EnumSet<FilterRenderingMode> preferredFilterRenderingModes) const noexcept override;

    TextStream &ExternalRepresentation(TextStream &ts,
                                       FilterRepresentation representation) const noexcept override;
  };
}

KRYS_SPECIALIZE_TYPE_TRAITS_FILTER_FUNCTION(SourceGraphic)
