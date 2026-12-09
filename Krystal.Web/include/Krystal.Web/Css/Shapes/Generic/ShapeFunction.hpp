#pragma once

#include "Krystal.Core/Types/Variant.hpp"
#include "Krystal.Web/Css/Values/Keywords/ValueId.hpp"

namespace krys::web::css
{
  // <by-to> = by | to
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-by-to
  // Indicates if a command is relative or absolute.
  using CommandAffinity = Variant<keywords::By, keywords::To>;

  // <arc-sweep> = cw | ccw
  using ArcSweep = Variant<keywords::Cw, keywords::Ccw>;

  // <arc-size> = large | small
  using ArcSize = Variant<keywords::Large, keywords::Small>;

  // <control-point-anchor> = start | end | origin
  using ControlPointAnchor = Variant<keywords::Start, keywords::End, keywords::Origin>;
}
