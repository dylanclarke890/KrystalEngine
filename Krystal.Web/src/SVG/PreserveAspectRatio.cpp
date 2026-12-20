#include "Krystal.Web/SVG/PreserveAspectRatio.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include <algorithm>
#include <array>

namespace krys::web::svg
{
  namespace
  {
    struct AlignmentKeyword
    {
      Alignment Value;
      utf8_stringview Keyword;
    };

    constexpr std::array AlignmentKeywords {
      AlignmentKeyword {Alignment::None, u8"none"},
      AlignmentKeyword {Alignment::XMinYMin, u8"xMinYMin"},
      AlignmentKeyword {Alignment::XMidYMin, u8"xMidYMin"},
      AlignmentKeyword {Alignment::XMaxYMin, u8"xMaxYMin"},
      AlignmentKeyword {Alignment::XMinYMid, u8"xMinYMid"},
      AlignmentKeyword {Alignment::XMidYMid, u8"xMidYMid"},
      AlignmentKeyword {Alignment::XMaxYMid, u8"xMaxYMid"},
      AlignmentKeyword {Alignment::XMinYMax, u8"xMinYMax"},
      AlignmentKeyword {Alignment::XMidYMax, u8"xMidYMax"},
      AlignmentKeyword {Alignment::XMaxYMax, u8"xMaxYMax"},
    };

    /// @brief How far along the free space @p align puts the viewBox: 0 for min, 0.5 for mid, 1 for max.
    KRYS_NODISCARD constexpr std::pair<double, double> AlignmentFractions(Alignment align) noexcept
    {
      auto index = static_cast<uint8>(align) - static_cast<uint8>(Alignment::XMinYMin);
      return {(index % 3) / 2.0, (index / 3) / 2.0};
    }

    void SkipPreserveAspectRatioWhitespace(DOMStringView &buffer) noexcept
    {
      while (!buffer.empty() && text::IsASCIIWhitespace(buffer.front()))
      {
        buffer.remove_prefix(1);
      }
    }

    /// @brief The run of ASCII letters at the start of @p buffer, consumed.
    KRYS_NODISCARD DOMStringView ConsumePreserveAspectRatioKeyword(DOMStringView &buffer) noexcept
    {
      auto end = std::ranges::find_if_not(buffer, [](auto c) { return text::IsASCIIAlpha(c); });
      auto keyword = buffer.substr(0, static_cast<size_t>(end - buffer.begin()));
      buffer.remove_prefix(keyword.size());
      return keyword;
    }
  }

  Maybe<PreserveAspectRatio> PreserveAspectRatio::Parse(DOMStringView string) noexcept
  {
    auto value = ParsePrefix(string);
    return value && string.empty() ? value : null;
  }

  Maybe<PreserveAspectRatio> PreserveAspectRatio::ParsePrefix(DOMStringView &buffer) noexcept
  {
    // <align> <meetOrSlice>?, with the keywords' case as given, as Chrome takes them.
    auto rest = buffer;
    SkipPreserveAspectRatioWhitespace(rest);
    auto alignKeyword = ConsumePreserveAspectRatioKeyword(rest);
    auto align = std::ranges::find(AlignmentKeywords, alignKeyword, &AlignmentKeyword::Keyword);
    if (align == AlignmentKeywords.end())
    {
      return null;
    }
    PreserveAspectRatio value {align->Value, svg::MeetOrSlice::Meet};
    SkipPreserveAspectRatioWhitespace(rest);
    auto afterAlign = rest;
    auto meetOrSliceKeyword = ConsumePreserveAspectRatioKeyword(rest);
    if (meetOrSliceKeyword == u8"slice")
    {
      value._meetOrSlice = svg::MeetOrSlice::Slice;
    }
    else if (meetOrSliceKeyword != u8"meet")
    {
      rest = afterAlign;
    }
    SkipPreserveAspectRatioWhitespace(rest);
    buffer = rest;
    return value;
  }

  AffineTransform PreserveAspectRatio::ViewBoxTransform(const RectF &viewBox,
                                                        SizeF viewportSize) const noexcept
  {
    if (viewBox.IsEmpty() || viewportSize.IsEmpty())
    {
      return {};
    }
    // 1. Let vb-x, vb-y, vb-width, vb-height be the min-x, min-y, width and height values of the viewBox
    //    attribute respectively.
    double vbX = viewBox.X();
    double vbY = viewBox.Y();
    double vbWidth = viewBox.Width();
    double vbHeight = viewBox.Height();
    // 2. Let e-x, e-y, e-width, e-height be the position and size of the element respectively.
    double eWidth = viewportSize.Width();
    double eHeight = viewportSize.Height();
    // 3. Let align be the align value of preserveAspectRatio, or 'xMidYMid' if preserveAspectRatio is not
    //    defined.
    // 4. Let meetOrSlice be the meetOrSlice value of preserveAspectRatio, or 'meet' if preserveAspectRatio is
    //    not defined or if meetOrSlice is missing from this value.
    // 5. Initialize scale-x to e-width/vb-width.
    double scaleX = eWidth / vbWidth;
    // 6. Initialize scale-y to e-height/vb-height.
    double scaleY = eHeight / vbHeight;
    // 7. If align is not 'none' and meetOrSlice is 'meet', set the larger of scale-x and scale-y to the
    //    smaller.
    if (_align != svg::Alignment::None && _meetOrSlice == svg::MeetOrSlice::Meet)
    {
      scaleX = scaleY = std::min(scaleX, scaleY);
    }
    // 8. Otherwise, if align is not 'none' and meetOrSlice is 'slice', set the smaller of scale-x and scale-y
    //    to the larger.
    else if (_align != svg::Alignment::None && _meetOrSlice == svg::MeetOrSlice::Slice)
    {
      scaleX = scaleY = std::max(scaleX, scaleY);
    }
    // 9. Initialize translate-x to e-x - (vb-x * scale-x).
    double translateX = -vbX * scaleX;
    // 10. Initialize translate-y to e-y - (vb-y * scale-y)
    double translateY = -vbY * scaleY;
    // 11-14. Add the free space times how far along xMid, xMax, yMid or yMax put the viewBox.
    if (_align != svg::Alignment::None)
    {
      auto [fractionX, fractionY] = AlignmentFractions(_align);
      translateX += (eWidth - vbWidth * scaleX) * fractionX;
      translateY += (eHeight - vbHeight * scaleY) * fractionY;
    }
    // The transform is translate(translate-x, translate-y) scale(scale-x, scale-y).
    AffineTransform transform;
    transform.Translate(translateX, translateY);
    transform.ScaleNonUniform(scaleX, scaleY);
    return transform;
  }

  void PreserveAspectRatio::FitImage(RectF &destinationRect, RectF &sourceRect) const noexcept
  {
    if (_align == svg::Alignment::None || sourceRect.IsEmpty() || destinationRect.IsEmpty())
    {
      return;
    }
    auto [fractionX, fractionY] = AlignmentFractions(_align);
    float scaleX = destinationRect.Width() / sourceRect.Width();
    float scaleY = destinationRect.Height() / sourceRect.Height();
    if (_meetOrSlice == svg::MeetOrSlice::Meet)
    {
      // The whole image is drawn, as large as fits, aligned in the destination.
      float scale = std::min(scaleX, scaleY);
      SizeF size {sourceRect.Width() * scale, sourceRect.Height() * scale};
      destinationRect = {
        destinationRect.X() + static_cast<float>((destinationRect.Width() - size.Width()) * fractionX),
        destinationRect.Y() + static_cast<float>((destinationRect.Height() - size.Height()) * fractionY),
        size.Width(), size.Height()};
      return;
    }
    // The image covers the destination; the part of it that's drawn is aligned in the image.
    float scale = std::max(scaleX, scaleY);
    SizeF size {destinationRect.Width() / scale, destinationRect.Height() / scale};
    sourceRect = {sourceRect.X() + static_cast<float>((sourceRect.Width() - size.Width()) * fractionX),
                  sourceRect.Y() + static_cast<float>((sourceRect.Height() - size.Height()) * fractionY),
                  size.Width(), size.Height()};
  }

  DOMString PreserveAspectRatio::ToString() const noexcept
  {
    auto align = std::ranges::find(AlignmentKeywords, _align, &AlignmentKeyword::Value);
    StringBuilder builder;
    builder.Append(align->Keyword, _meetOrSlice == svg::MeetOrSlice::Meet ? u8" meet" : u8" slice");
    return krys::move(builder).ToString();
  }
}
