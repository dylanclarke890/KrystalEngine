/*
 * Copyright (C) 2006 Apple Inc. All rights reserved.
 * Copyright (C) 2012 Rik Cabanier (cabanier@adobe.com)
 * Copyright (C) 2014 Adobe Systems Incorporated. All rights reserved.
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
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Paint/PaintTextStream.hpp"
#include "Krystal.Core/Strings/TextStream.hpp"

namespace krys
{
  TextStream &operator<<(TextStream &ts, BlendMode blendMode) noexcept
  {
    return ts << BlendModeName(blendMode);
  }

  TextStream &operator<<(TextStream &ts, GradientSpreadMethod spreadMethod) noexcept
  {
    switch (spreadMethod)
    {
      case GradientSpreadMethod::Pad:     ts << "pad"; break;
      case GradientSpreadMethod::Reflect: ts << "reflect"; break;
      case GradientSpreadMethod::Repeat:  ts << "repeat"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, CompositeOperator op) noexcept
  {
    switch (op)
    {
      case CompositeOperator::Clear:           ts << "clear"; break;
      case CompositeOperator::Copy:            ts << "copy"; break;
      case CompositeOperator::SourceOver:      ts << "source-over"; break;
      case CompositeOperator::SourceIn:        ts << "source-in"; break;
      case CompositeOperator::SourceOut:       ts << "source-out"; break;
      case CompositeOperator::SourceAtop:      ts << "source-atop"; break;
      case CompositeOperator::DestinationOver: ts << "destination-over"; break;
      case CompositeOperator::DestinationIn:   ts << "destination-in"; break;
      case CompositeOperator::DestinationOut:  ts << "destination-out"; break;
      case CompositeOperator::DestinationAtop: ts << "destination-atop"; break;
      case CompositeOperator::Xor:             ts << "xor"; break;
      case CompositeOperator::PlusDarker:      ts << "darker"; break;
      case CompositeOperator::PlusLighter:     ts << "lighter"; break;
      case CompositeOperator::Difference:      ts << "difference"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, CompositeMode compositeMode) noexcept
  {
    ts.DumpProperty(u8"composite-operation", compositeMode.Operation);
    ts.DumpProperty(u8"blend-mode", compositeMode.BlendMode);
    return ts;
  }

  TextStream &operator<<(TextStream &ts, WindRule rule) noexcept
  {
    switch (rule)
    {
      case WindRule::NonZero: ts << "NON-ZERO"; break;
      case WindRule::EvenOdd: ts << "EVEN-ODD"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, LineCap capStyle) noexcept
  {
    switch (capStyle)
    {
      case LineCap::Butt:   ts << "BUTT"; break;
      case LineCap::Round:  ts << "ROUND"; break;
      case LineCap::Square: ts << "SQUARE"; break;
    }
    return ts;
  }

  TextStream &operator<<(TextStream &ts, LineJoin joinStyle) noexcept
  {
    switch (joinStyle)
    {
      case LineJoin::Miter: ts << "MITER"; break;
      case LineJoin::Round: ts << "ROUND"; break;
      case LineJoin::Bevel: ts << "BEVEL"; break;
    }
    return ts;
  }
}
