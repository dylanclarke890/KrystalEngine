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
      {CommandAffinity::By, KeywordId::By},
      {CommandAffinity::To, KeywordId::To},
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
      {ArcSweep::Cw, KeywordId::Cw},
      {ArcSweep::Ccw, KeywordId::Ccw},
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
      {ArcSize::Large, KeywordId::Large},
      {ArcSize::Small, KeywordId::Small},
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
      {ControlPointAnchor::Start, KeywordId::Start},
      {ControlPointAnchor::End, KeywordId::End},
      {ControlPointAnchor::Origin, KeywordId::Origin},
    });
  }
}
