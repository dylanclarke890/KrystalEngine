/*
 * Copyright (C) 2024 Samuel Weinig <sam@webkit.org>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Css/Modules/Shapes/Specified/ShapeFunction.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Css/Modules/Values/Specified/NumericTypesSerialisation.hpp"

namespace krys::web::css
{
  namespace
  {
    void AppendKeyword(StringBuilder &builder, ValueId keyword) noexcept
    {
      builder.Append(ToLower(keyword));
    }

    // Writes ` <keyword> `.
    void AppendSpacedKeyword(StringBuilder &builder, ValueId keyword) noexcept
    {
      builder.Append(u8" ");
      AppendKeyword(builder, keyword);
      builder.Append(u8" ");
    }

    // Writes `<affinity> <offset>`, shared by the `to`/`by` halves of every command.
    template <typename T>
    void SerialiseAffinityAndOffset(StringBuilder &builder, const SerialisationContext &context,
                                    const T &value) noexcept
    {
      AppendKeyword(builder, value.Affinity.Value);
      builder.Append(u8" ");
      Serialise(builder, context, value.Offset);
    }

    // Writes `<name> <to-by>`, shared by every command.
    template <typename T>
    void SerialiseNameAndToBy(StringBuilder &builder, const SerialisationContext &context,
                              const T &value) noexcept
    {
      AppendKeyword(builder, value.Name);
      builder.Append(u8" ");
      Serialise(builder, context, value.ToBy);
    }

    template <typename T>
    void SerialiseControlPoint(StringBuilder &builder, const SerialisationContext &context,
                               const T &value) noexcept
    {
      Serialise(builder, context, value.Offset);

      if (value.Anchor)
      {
        AppendSpacedKeyword(builder, ValueId::From);
        Serialise(builder, context, *value.Anchor);
      }
    }

    template <typename T>
    void SerialiseCurveToBy(StringBuilder &builder, const SerialisationContext &context,
                            const T &value) noexcept
    {
      SerialiseAffinityAndOffset(builder, context, value);

      AppendSpacedKeyword(builder, ValueId::With);
      Serialise(builder, context, value.ControlPoint1);
      if (value.ControlPoint2)
      {
        builder.Append(u8" / ");
        Serialise(builder, context, *value.ControlPoint2);
      }
    }

    template <typename T>
    void SerialiseSmoothToBy(StringBuilder &builder, const SerialisationContext &context,
                             const T &value) noexcept
    {
      SerialiseAffinityAndOffset(builder, context, value);

      if (value.ControlPoint)
      {
        AppendSpacedKeyword(builder, ValueId::With);
        Serialise(builder, context, *value.ControlPoint);
      }
    }
  }

  void Serialiser<specified::ToPosition>::operator()(StringBuilder &builder,
                                                     const SerialisationContext &context,
                                                     const specified::ToPosition &value) noexcept
  {
    // <to-position> = to <position>

    SerialiseAffinityAndOffset(builder, context, value);
  }

  void Serialiser<specified::ByCoordinatePair>::operator()(StringBuilder &builder,
                                                           const SerialisationContext &context,
                                                           const specified::ByCoordinatePair &value) noexcept
  {
    // <by-coordinate-pair> = by <coordinate-pair>

    SerialiseAffinityAndOffset(builder, context, value);
  }

  void Serialiser<specified::RelativeControlPoint>::operator()(
    StringBuilder &builder, const SerialisationContext &context,
    const specified::RelativeControlPoint &value) noexcept
  {
    // <relative-control-point> = [<coordinate-pair> [from [start | end | origin]]?]
    // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    SerialiseControlPoint(builder, context, value);
  }

  void Serialiser<specified::AbsoluteControlPoint>::operator()(
    StringBuilder &builder, const SerialisationContext &context,
    const specified::AbsoluteControlPoint &value) noexcept
  {
    // <to-control-point> = [<position> | <relative-control-point>]
    // Specified https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    // Representation diverges from grammar due to overlap between <position> and <relative-control-point>.

    SerialiseControlPoint(builder, context, value);
  }

  void Serialiser<specified::MoveCommand>::operator()(StringBuilder &builder,
                                                      const SerialisationContext &context,
                                                      const specified::MoveCommand &value) noexcept
  {
    // <move-command> = move [to <position>] | [by <coordinate-pair>]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-move-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    SerialiseNameAndToBy(builder, context, value);
  }

  void Serialiser<specified::LineCommand>::operator()(StringBuilder &builder,
                                                      const SerialisationContext &context,
                                                      const specified::LineCommand &value) noexcept
  {
    // <line-command> = line [to <position>] | [by <coordinate-pair>]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-line-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    SerialiseNameAndToBy(builder, context, value);
  }

  void Serialiser<specified::HLineCommand::To>::operator()(StringBuilder &builder,
                                                           const SerialisationContext &context,
                                                           const specified::HLineCommand::To &value) noexcept
  {
    SerialiseAffinityAndOffset(builder, context, value);
  }

  void Serialiser<specified::HLineCommand::By>::operator()(StringBuilder &builder,
                                                           const SerialisationContext &context,
                                                           const specified::HLineCommand::By &value) noexcept
  {
    SerialiseAffinityAndOffset(builder, context, value);
  }

  void Serialiser<specified::HLineCommand>::operator()(StringBuilder &builder,
                                                       const SerialisationContext &context,
                                                       const specified::HLineCommand &value) noexcept
  {
    // <horizontal-line-command> = hline [ to [ <length-percentage> | left | center | right
    //                                           | x-start | x-end ]
    //                                  | by <length-percentage> ]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611

    SerialiseNameAndToBy(builder, context, value);
  }

  void Serialiser<specified::VLineCommand::To>::operator()(StringBuilder &builder,
                                                           const SerialisationContext &context,
                                                           const specified::VLineCommand::To &value) noexcept
  {
    SerialiseAffinityAndOffset(builder, context, value);
  }

  void Serialiser<specified::VLineCommand::By>::operator()(StringBuilder &builder,
                                                           const SerialisationContext &context,
                                                           const specified::VLineCommand::By &value) noexcept
  {
    SerialiseAffinityAndOffset(builder, context, value);
  }

  void Serialiser<specified::VLineCommand>::operator()(StringBuilder &builder,
                                                       const SerialisationContext &context,
                                                       const specified::VLineCommand &value) noexcept
  {
    // <vertical-line-command> = vline [ to [ <length-percentage> | top | center | bottom | y-start | y-end ]
    //                                | by <length-percentage> ]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-hv-line-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2426552611

    SerialiseNameAndToBy(builder, context, value);
  }

  void Serialiser<specified::CurveCommand::To>::operator()(StringBuilder &builder,
                                                           const SerialisationContext &context,
                                                           const specified::CurveCommand::To &value) noexcept
  {
    SerialiseCurveToBy(builder, context, value);
  }

  void Serialiser<specified::CurveCommand::By>::operator()(StringBuilder &builder,
                                                           const SerialisationContext &context,
                                                           const specified::CurveCommand::By &value) noexcept
  {
    SerialiseCurveToBy(builder, context, value);
  }

  void Serialiser<specified::CurveCommand>::operator()(StringBuilder &builder,
                                                       const SerialisationContext &context,
                                                       const specified::CurveCommand &value) noexcept
  {
    // <curve-command> = curve [to <position> with <to-control-point> [/ <to-control-point>]?]
    //                       | [by <coordinate-pair> with <relative-control-point>
    //                          [/ <relative-control-point>]?]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-curve-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    SerialiseNameAndToBy(builder, context, value);
  }

  void
    Serialiser<specified::SmoothCommand::To>::operator()(StringBuilder &builder,
                                                         const SerialisationContext &context,
                                                         const specified::SmoothCommand::To &value) noexcept
  {
    SerialiseSmoothToBy(builder, context, value);
  }

  void
    Serialiser<specified::SmoothCommand::By>::operator()(StringBuilder &builder,
                                                         const SerialisationContext &context,
                                                         const specified::SmoothCommand::By &value) noexcept
  {
    SerialiseSmoothToBy(builder, context, value);
  }

  void Serialiser<specified::SmoothCommand>::operator()(StringBuilder &builder,
                                                        const SerialisationContext &context,
                                                        const specified::SmoothCommand &value) noexcept
  {
    // <smooth-command> = smooth [to <position> [with <to-control-point>]?]
    //                         | [by <coordinate-pair> [with <relative-control-point>]?]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-smooth-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    SerialiseNameAndToBy(builder, context, value);
  }

  void Serialiser<specified::ArcCommand>::operator()(StringBuilder &builder,
                                                     const SerialisationContext &context,
                                                     const specified::ArcCommand &value) noexcept
  {
    // <arc-command> = arc [to <position>] | [by <coordinate-pair>] of <length-percentage>{1,2}
    //                     [<arc-sweep>? || <arc-size>? || [rotate <angle>]?]
    // https://drafts.csswg.org/css-shapes-2/#typedef-shape-arc-command
    // Modified by https://github.com/w3c/csswg-drafts/issues/10649#issuecomment-2412816773

    SerialiseNameAndToBy(builder, context, value);

    AppendSpacedKeyword(builder, ValueId::Of);
    if (value.Size.Width() == value.Size.Height())
    {
      Serialise(builder, context, value.Size.Width());
    }
    else
    {
      Serialise(builder, context, value.Size);
    }

    if (!std::holds_alternative<keywords::Ccw>(value.ArcSweep))
    {
      builder.Append(u8" ");
      Serialise(builder, context, value.ArcSweep);
    }

    if (!std::holds_alternative<keywords::Small>(value.ArcSize))
    {
      builder.Append(u8" ");
      Serialise(builder, context, value.ArcSize);
    }

    if (value.Rotation != 0_css_deg)
    {
      AppendSpacedKeyword(builder, ValueId::Rotate);
      Serialise(builder, context, value.Rotation);
    }
  }

  void Serialiser<specified::Shape>::operator()(StringBuilder &builder, const SerialisationContext &context,
                                                const specified::Shape &value) noexcept
  {
    // shape() = shape( <'fill-rule'>? from <coordinate-pair>, <shape-command>#)

    if (value.FillRule && !std::holds_alternative<keywords::Nonzero>(*value.FillRule))
    {
      Serialise(builder, context, *value.FillRule);
      builder.Append(u8" ");
    }

    AppendKeyword(builder, ValueId::From);
    builder.Append(u8" ");
    Serialise(builder, context, value.StartingPoint);
    builder.Append(u8", ");
    Serialise(builder, context, value.Commands);
  }
}
