/*
 * Copyright (C) 2004, 2005, 2008 Nikolas Zimmermann <zimmermann@kde.org>
 * Copyright (C) 2004, 2005, 2006, 2007 Rob Buis <buis@kde.org>
 * Copyright (C) 2007 Eric Seidel <eric@webkit.org>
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

#include "Krystal.Web/SVG/SVGTransformable.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Strings/ParsingUtilities.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/SVGTransform.hpp"

namespace krys::web
{
  namespace
  {
    int32 ParseTransformParamList(DOMStringView &buffer, Span<float, 6> values, int32 required,
                                  int32 optional) noexcept
    {
      int32 optionalParams = 0, requiredParams = 0;

      if (!svg::SkipWhitespace(buffer) || buffer.front() != u8'(')
      {
        return -1;
      }

      buffer.remove_prefix(1);

      svg::SkipWhitespace(buffer);

      while (requiredParams < required)
      {
        if (buffer.empty())
        {
          return -1;
        }
        auto parsedNumber = svg::ParseNumber(buffer, svg::SuffixSkippingPolicy::DontSkip);
        if (!parsedNumber)
        {
          return -1;
        }
        values[requiredParams] = *parsedNumber;
        requiredParams++;
        if (requiredParams < required)
        {
          svg::SkipCommaWhitespace(buffer);
        }
      }
      if (!svg::SkipWhitespace(buffer))
      {
        return -1;
      }

      bool delimParsed = svg::SkipCommaWhitespace(buffer);

      if (buffer.empty())
      {
        return -1;
      }

      if (buffer.front() == u8')')
      {
        // skip optionals
        buffer.remove_prefix(1);
        if (delimParsed)
        {
          return -1;
        }
      }
      else
      {
        while (optionalParams < optional)
        {
          if (buffer.empty())
          {
            return -1;
          }
          auto parsedNumber = svg::ParseNumber(buffer, svg::SuffixSkippingPolicy::DontSkip);
          if (!parsedNumber)
          {
            return -1;
          }
          values[requiredParams + optionalParams] = *parsedNumber;
          optionalParams++;
          if (optionalParams < optional)
          {
            svg::SkipCommaWhitespace(buffer);
          }
        }

        if (!svg::SkipWhitespace(buffer))
        {
          return -1;
        }

        delimParsed = svg::SkipCommaWhitespace(buffer);

        if (buffer.empty() || buffer.front() != u8')' || delimParsed)
        {
          return -1;
        }
        buffer.remove_prefix(1);
      }

      return requiredParams + optionalParams;
    }

    // These should be kept in sync with enum SVGTransformType
    constexpr Array<int32, 7> RequiredValuesForType {0, 6, 1, 1, 1, 1, 1};
    constexpr Array<int32, 7> OptionalValuesForType {0, 0, 1, 1, 2, 0, 0};
  }

  SVGTransformable::~SVGTransformable() noexcept = default;

  bool SVGTransformable::ParseAndReplaceTransform(svg::TransformType type, DOMStringView &buffer,
                                                  SVGTransform &transform) noexcept
  {
    krys_assert(type == transform.Value().Type());
    if (type == svg::TransformType::Unknown)
    {
      return false;
    }

    Array<float, 6> values {0, 0, 0, 0, 0, 0};
    int32 valueCount =
      ParseTransformParamList(buffer, values, RequiredValuesForType[krys::ToUnderlying(type)],
                              OptionalValuesForType[krys::ToUnderlying(type)]);
    if (valueCount < 0)
    {
      return false;
    }

    switch (type)
    {
      case svg::TransformType::Unknown: krys_assert_msg(false, "Not reached"); return false;
      case svg::TransformType::SkewX:   transform.Value().SetSkewX(values[0]); return true;
      case svg::TransformType::SkewY:   transform.Value().SetSkewY(values[0]); return true;
      case svg::TransformType::Scale:
        if (valueCount == 1)
        {
          transform.Value().SetScale(values[0], values[0]);
        }
        else
        {
          transform.Value().SetScale(values[0], values[1]);
        }
        return true;
      case svg::TransformType::Translate:
        if (valueCount == 1)
        {
          transform.Value().SetTranslate(values[0], 0);
        }
        else
        {
          transform.Value().SetTranslate(values[0], values[1]);
        }
        return true;
      case svg::TransformType::Rotate:
        if (valueCount == 1)
        {
          transform.Value().SetRotate(values[0], 0, 0);
        }
        else
        {
          transform.Value().SetRotate(values[0], values[1], values[2]);
        }
        return true;
      case svg::TransformType::Matrix:
        transform.Value().SetMatrix(
          AffineTransform(values[0], values[1], values[2], values[3], values[4], values[5]));
        return true;
    }

    return false;
  }

  RefPtr<SVGTransform> SVGTransformable::ParseTransform(svg::TransformType type,
                                                        DOMStringView &buffer) noexcept
  {
    if (type == svg::TransformType::Unknown)
    {
      return nullptr;
    }

    Array<float, 6> values {0, 0, 0, 0, 0, 0};
    int32 valueCount =
      ParseTransformParamList(buffer, values, RequiredValuesForType[krys::ToUnderlying(type)],
                              OptionalValuesForType[krys::ToUnderlying(type)]);
    if (valueCount < 0)
    {
      return nullptr;
    }

    switch (type)
    {
      case svg::TransformType::Unknown: krys_assert_msg(false, "Not reached"); return nullptr;
      case svg::TransformType::SkewX:
      {
        svg::Transform transform;
        transform.SetSkewX(values[0]);
        return SVGTransform::Create(krys::move(transform));
      }
      case svg::TransformType::SkewY:
      {
        svg::Transform transform;
        transform.SetSkewY(values[0]);
        return SVGTransform::Create(krys::move(transform));
      }
      case svg::TransformType::Scale:
      {
        auto resultValue = [&]()
        {
          // Spec: if only one param given, assume uniform scaling
          if (valueCount == 1)
          {
            return svg::Transform::Scaling({values[0], values[0]});
          }
          return svg::Transform::Scaling({values[0], values[1]});
        };
        return SVGTransform::Create(resultValue());
      }
      case svg::TransformType::Translate:
      {
        // Spec: if only one param given, assume 2nd param to be 0
        if (valueCount == 1)
        {
          return SVGTransform::Create(svg::Transform::Translation({values[0], 0}));
        }
        return SVGTransform::Create(svg::Transform::Translation({values[0], values[1]}));
      }
      case svg::TransformType::Rotate:
      {
        auto resultValue = [&]()
        {
          if (valueCount == 1)
          {
            return svg::Transform::Rotation(values[0], {});
          }
          return svg::Transform::Rotation(values[0], {values[1], values[2]});
        };
        return SVGTransform::Create(resultValue());
      }
      case svg::TransformType::Matrix:
      {
        svg::Transform transform;
        transform.SetMatrix(
          AffineTransform(values[0], values[1], values[2], values[3], values[4], values[5]));
        return SVGTransform::Create(transform);
      }
    }

    return nullptr;
  }

  Maybe<svg::TransformType> SVGTransformable::ParseTransformTypeFromString(DOMStringView string) noexcept
  {
    return ParseTransformType(string);
  }

  Maybe<svg::TransformType> SVGTransformable::ParseTransformType(DOMStringView &buffer) noexcept
  {
    if (buffer.empty())
    {
      return {};
    }

    if (buffer.front() == u8's')
    {
      if (text::SkipCharactersExactly(buffer, u8"skewX"))
      {
        return svg::TransformType::SkewX;
      }
      if (text::SkipCharactersExactly(buffer, u8"skewY"))
      {
        return svg::TransformType::SkewY;
      }
      if (text::SkipCharactersExactly(buffer, u8"scale"))
      {
        return svg::TransformType::Scale;
      }
      return {};
    }
    if (text::SkipCharactersExactly(buffer, u8"translate"))
    {
      return svg::TransformType::Translate;
    }
    if (text::SkipCharactersExactly(buffer, u8"rotate"))
    {
      return svg::TransformType::Rotate;
    }
    if (text::SkipCharactersExactly(buffer, u8"matrix"))
    {
      return svg::TransformType::Matrix;
    }
    return {};
  }
}
