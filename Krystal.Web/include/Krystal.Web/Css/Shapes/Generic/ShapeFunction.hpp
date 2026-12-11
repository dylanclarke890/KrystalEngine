#pragma once

#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordEnum.hpp"

namespace krys::web::css
{
  // <by-to> = by | to
  // https://drafts.csswg.org/css-shapes-2/#typedef-shape-by-to
  // Indicates if a command is relative or absolute.
  enum class CommandAffinity : bool
  {
    By,
    To,
  };

  consteval CommandAffinity MaxEnumValue(CommandAffinity) noexcept
  {
    return CommandAffinity::To;
  }

  consteval auto EnumKeywords(CommandAffinity) noexcept
  {
    return KeywordTable<CommandAffinity>({
      {CommandAffinity::By, ValueId::By},
      {CommandAffinity::To, ValueId::To},
    });
  }

  // <arc-sweep> = cw | ccw
  enum class ArcSweep : bool
  {
    Cw,
    Ccw,
  };

  consteval ArcSweep MaxEnumValue(ArcSweep) noexcept
  {
    return ArcSweep::Ccw;
  }

  consteval auto EnumKeywords(ArcSweep) noexcept
  {
    return KeywordTable<ArcSweep>({
      {ArcSweep::Cw, ValueId::Cw},
      {ArcSweep::Ccw, ValueId::Ccw},
    });
  }

  // <arc-size> = large | small
  enum class ArcSize : bool
  {
    Large,
    Small,
  };

  consteval ArcSize MaxEnumValue(ArcSize) noexcept
  {
    return ArcSize::Small;
  }

  consteval auto EnumKeywords(ArcSize) noexcept
  {
    return KeywordTable<ArcSize>({
      {ArcSize::Large, ValueId::Large},
      {ArcSize::Small, ValueId::Small},
    });
  }

  // <control-point-anchor> = start | end | origin
  enum class ControlPointAnchor : uint8
  {
    Start,
    End,
    Origin,
  };

  consteval ControlPointAnchor MaxEnumValue(ControlPointAnchor) noexcept
  {
    return ControlPointAnchor::Origin;
  }

  consteval auto EnumKeywords(ControlPointAnchor) noexcept
  {
    return KeywordTable<ControlPointAnchor>({
      {ControlPointAnchor::Start, ValueId::Start},
      {ControlPointAnchor::End, ValueId::End},
      {ControlPointAnchor::Origin, ValueId::Origin},
    });
  }
}
