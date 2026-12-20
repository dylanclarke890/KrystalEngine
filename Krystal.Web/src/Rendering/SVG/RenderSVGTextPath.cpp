/*
 * Copyright (C) 2007 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2025 Samuel Weinig <sam@webkit.org>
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

#include "Krystal.Web/Rendering/SVG/RenderSVGTextPath.hpp"
#include "Krystal.Web/Rendering/SVG/SVGPathData.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextPathElement.hpp"

namespace krys::web
{
  RenderSVGTextPath::RenderSVGTextPath(SVGTextPathElement &element, css::ComputedStyle &&style) noexcept
      : RenderSVGInline(Type::SVGTextPath, element, krys::move(style))
  {
    krys_debug_assert(IsRenderSVGTextPath());
  }

  RenderSVGTextPath::~RenderSVGTextPath() noexcept = default;

  SVGTextPathElement &RenderSVGTextPath::TextPathElement() const noexcept
  {
    return Downcast<SVGTextPathElement>(RenderSVGInline::GraphicsElement());
  }

  SVGGeometryElement *RenderSVGTextPath::TargetElement() const noexcept
  {
    // The path attribute is used rather than href.
    if (TextPathElement().PathAttribute())
    {
      return nullptr;
    }
    auto target = svg::TargetElement(TextPathElement().Href(), TextPathElement().TreeScopeForSVGReferences());
    auto *svgElement = DynamicDowncast<SVGElement>(target.Element.get());
    return svgElement ? DynamicDowncast<SVGGeometryElement>(*svgElement) : nullptr;
  }

  Path RenderSVGTextPath::LayoutPath() const noexcept
  {
    if (auto *pathAttribute = TextPathElement().PathAttribute())
    {
      return pathAttribute->ToPath();
    }

    RefPtr element = ShareRefPtr(TargetElement());
    if (!element)
    {
      return {};
    }

    // The referenced element's path is in the <text>'s user space, its transform applying on top.
    // https://svgwg.org/svg2-draft/text.html#TextPathElementHrefAttribute
    auto path = PathFromGraphicsElement(*element);
    path.Transform(element->AnimatedLocalTransform());
    return path;
  }

  const svg::Length &RenderSVGTextPath::StartOffset() const noexcept
  {
    return TextPathElement().StartOffset();
  }
}
