#include "Krystal.Web/SVG/Elements/SVGAnimationElement.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/SVG/Internals/ParserUtilities.hpp"
#include "Krystal.Web/SVG/Properties/PropertyOwnerRegistry.hpp"
#include "Krystal.Web/SVG/SVGNames.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace krys::web
{
  namespace
  {
    // @p string without the leading and trailing characters @p isWhitespace matches.
    template <typename TPredicate>
    KRYS_NODISCARD DOMStringView TrimAnimationValue(DOMStringView string, TPredicate isWhitespace) noexcept
    {
      while (!string.empty() && isWhitespace(string.front()))
      {
        string.remove_prefix(1);
      }
      while (!string.empty() && isWhitespace(string.back()))
      {
        string.remove_suffix(1);
      }
      return string;
    }

    // The parts of @p string between semicolons, trimmed of ASCII whitespace.
    KRYS_NODISCARD List<DOMStringView> SplitAnimationList(DOMStringView string) noexcept
    {
      List<DOMStringView> parts;
      while (true)
      {
        auto separator = string.find(u8';');
        parts.push_back(TrimAnimationValue(string.substr(0, separator), &text::IsASCIIWhitespace<char8_t>));
        if (separator == DOMStringView::npos)
        {
          return parts;
        }
        string.remove_prefix(separator + 1);
      }
    }

    // A semicolon-separated list of numbers from 0 to 1 (keyPoints); empty if any isn't one.
    KRYS_NODISCARD List<float> ParseUnitIntervalList(DOMStringView string) noexcept
    {
      List<float> numbers;
      for (auto part : SplitAnimationList(string))
      {
        auto number = svg::ToDouble(part);
        if (!number || *number < 0 || *number > 1)
        {
          return {};
        }
        numbers.push_back(static_cast<float>(*number));
      }
      return numbers;
    }

    // keyTimes: numbers from 0 to 1, starting at 0, each at least the one before it; empty if invalid.
    // @see https://www.w3.org/TR/2001/REC-smil-animation-20010904/#KeyTimesAttribute
    KRYS_NODISCARD List<float> ParseKeyTimes(DOMStringView string) noexcept
    {
      auto times = ParseUnitIntervalList(string);
      if (times.empty() || times.front() != 0 || times.back() == 0 || !std::ranges::is_sorted(times))
      {
        return {};
      }
      return times;
    }

    // keySplines: sets of four control points from 0 to 1, separated by semicolons; null if invalid.
    // @see https://www.w3.org/TR/2001/REC-smil-animation-20010904/#KeySplinesAttribute
    KRYS_NODISCARD Maybe<List<UnitBezier>> ParseKeySplines(DOMStringView string) noexcept
    {
      if (string.empty())
      {
        return null;
      }
      auto buffer = string;
      svg::SkipWhitespace(buffer);
      List<UnitBezier> splines;
      while (!buffer.empty())
      {
        std::array<float, 4> points;
        for (size_t i = 0; i < points.size(); ++i)
        {
          // The last number of a set is followed by a semicolon, not a comma.
          auto number = svg::ParseNumber(buffer, i + 1 < points.size() ? svg::SuffixSkippingPolicy::Skip
                                                                       : svg::SuffixSkippingPolicy::DontSkip);
          if (!number || *number < 0 || *number > 1)
          {
            return null;
          }
          points[i] = *number;
        }
        svg::SkipWhitespace(buffer);
        if (!buffer.empty() && buffer.front() == u8';')
        {
          buffer.remove_prefix(1);
        }
        svg::SkipWhitespace(buffer);
        splines.emplace_back(points[0], points[1], points[2], points[3]);
      }
      return splines;
    }
  }

  SVGAnimationElement::SVGAnimationElement(Document &document, svg::ElementInterface interface) noexcept
      : svg::SMILElement(document, CreateUnique<PropertyRegistry>(*this), interface), SVGTests(this)
  {
  }

#pragma region SVGAnimationElement

  ExceptionOr<float> SVGAnimationElement::GetStartTime() const noexcept
  {
    auto begin = IntervalBegin();
    if (!begin.IsFinite())
    {
      return Exception {ExceptionCode::InvalidStateError,
                        u8"The animation element does not have a current interval."};
    }
    return static_cast<float>(begin.Value());
  }

  float SVGAnimationElement::GetCurrentTime() const noexcept
  {
    return static_cast<float>(Elapsed().Value());
  }

  ExceptionOr<float> SVGAnimationElement::GetSimpleDuration() const noexcept
  {
    auto duration = SimpleDuration();
    if (!duration.IsFinite())
    {
      return Exception {ExceptionCode::NotSupportedError,
                        u8"The simple duration is not determined on the given element."};
    }
    return static_cast<float>(duration.Value());
  }

  void SVGAnimationElement::BeginElementAt(float offset) noexcept
  {
    krys_debug_assert(std::isfinite(offset));
    AddInstanceTime(Begin, Elapsed() + offset, svg::SMILTimeWithOrigin::Origin::Script);
  }

  void SVGAnimationElement::EndElementAt(float offset) noexcept
  {
    // An inactive element has no interval to end.
    krys_debug_assert(std::isfinite(offset));
    if (GetActiveState() != Inactive)
    {
      AddInstanceTime(End, Elapsed() + offset, svg::SMILTimeWithOrigin::Origin::Script);
    }
  }

#pragma endregion

  bool SVGAnimationElement::IsTargetAttributeCSSProperty(SVGElement *targetElement,
                                                         const QualifiedName &attributeName) noexcept
  {
    return targetElement->IsAnimatedStyleAttribute(attributeName);
  }

  bool SVGAnimationElement::IsAdditive() const noexcept
  {
    return AttributeValue(SVGNames::AdditiveAttr()) == DOMStringView {u8"sum"}
           || GetAnimationMode() == svg::AnimationMode::By;
  }

  bool SVGAnimationElement::IsAccumulated() const noexcept
  {
    // Cumulative animation isn't defined for to animation.
    return AttributeValue(SVGNames::AccumulateAttr()) == DOMStringView {u8"sum"}
           && GetAnimationMode() != svg::AnimationMode::To;
  }

  void SVGAnimationElement::AnimateAdditiveNumber(float progress, uint32 repeatCount, float from, float to,
                                                  float toAtEndOfDuration, float &animated) const noexcept
  {
    auto number = GetCalcMode() == svg::CalcMode::Discrete ? (progress < 0.5f ? from : to)
                                                           : from + (to - from) * progress;
    if (IsAccumulated() && repeatCount)
    {
      number += toAtEndOfDuration * static_cast<float>(repeatCount);
    }
    if (IsAdditive() && GetAnimationMode() != svg::AnimationMode::To)
    {
      animated += number;
    }
    else
    {
      animated = number;
    }
  }

  void SVGAnimationElement::AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                                             Maybe<DOMStringView> value) noexcept
  {
    auto string = value.value_or(DOMStringView {});
    if (name == SVGNames::ValuesAttr())
    {
      // White space around the values and the separators is ignored.
      _values.clear();
      if (value)
      {
        for (auto part : SplitAnimationList(string))
        {
          _values.emplace_back(part);
        }
      }
      UpdateAnimationMode();
    }
    else if (name == SVGNames::FromAttr() || name == SVGNames::ToAttr() || name == SVGNames::ByAttr())
    {
      UpdateAnimationMode();
    }
    else if (name == SVGNames::KeyTimesAttr())
    {
      _keyTimes = ParseKeyTimes(string);
    }
    else if (name == SVGNames::KeyPointsAttr())
    {
      // keyPoints is <animateMotion>'s, but timed here with keyTimes.
      if (Interface() == svg::ElementInterface::AnimateMotion)
      {
        _keyPoints = ParseUnitIntervalList(string);
      }
    }
    else if (name == SVGNames::KeySplinesAttr())
    {
      _keySplines = ParseKeySplines(string).value_or(List<UnitBezier> {});
    }
    else if (name == SVGNames::AttributeTypeAttr())
    {
      // CSS | XML | auto, initially auto.
      _attributeType = string == u8"CSS"   ? AttributeType::CSS
                       : string == u8"XML" ? AttributeType::XML
                                           : AttributeType::Auto;
    }
    else if (name == SVGNames::CalcModeAttr())
    {
      // discrete | linear | paced | spline, initially linear (paced for <animateMotion>).
      if (string == u8"discrete")
      {
        SetCalcMode(svg::CalcMode::Discrete);
      }
      else if (string == u8"linear")
      {
        SetCalcMode(svg::CalcMode::Linear);
      }
      else if (string == u8"paced")
      {
        SetCalcMode(svg::CalcMode::Paced);
      }
      else if (string == u8"spline")
      {
        SetCalcMode(svg::CalcMode::Spline);
      }
      else
      {
        SetCalcMode(Interface() == svg::ElementInterface::AnimateMotion ? svg::CalcMode::Paced
                                                                        : svg::CalcMode::Linear);
      }
    }
    SVGTests::ParseAttribute(name, value);
    svg::SMILElement::AttributeChanged(name, oldValue, value);
  }

  void SVGAnimationElement::SVGAttributeChanged(const QualifiedName &attributeName) noexcept
  {
    // The animation's own attributes make it start over.
    for (const auto *name :
         {&SVGNames::ValuesAttr(), &SVGNames::KeyTimesAttr(), &SVGNames::KeyPointsAttr(),
          &SVGNames::KeySplinesAttr(), &SVGNames::AttributeTypeAttr(), &SVGNames::CalcModeAttr(),
          &SVGNames::FromAttr(), &SVGNames::ToAttr(), &SVGNames::ByAttr()})
    {
      if (name->Matches(attributeName))
      {
        AnimationAttributeChanged();
        return;
      }
    }
    if (SVGTests::PropertyRegistry::IsKnownAttribute(attributeName))
    {
      AnimationAttributeChanged();
      return;
    }
    svg::SMILElement::SVGAttributeChanged(attributeName);
  }

  void SVGAnimationElement::AnimationAttributeChanged() noexcept
  {
    _animationValid = false;
    SetInactive();
  }

  void SVGAnimationElement::ResetAnimation() noexcept
  {
    _lastFrom = null;
    _lastTo = null;
  }

  void SVGAnimationElement::UpdateAnimationMode() noexcept
  {
    // values overrides from, to and by; to overrides by.
    if (AttributeValue(SVGNames::ValuesAttr()))
    {
      SetAnimationMode(svg::AnimationMode::Values);
    }
    else if (!ToValue().empty())
    {
      SetAnimationMode(FromValue().empty() ? svg::AnimationMode::To : svg::AnimationMode::FromTo);
    }
    else if (!ByValue().empty())
    {
      SetAnimationMode(FromValue().empty() ? svg::AnimationMode::By : svg::AnimationMode::FromBy);
    }
    else
    {
      SetAnimationMode(svg::AnimationMode::None);
    }
  }

  DOMString SVGAnimationElement::FromValue() const noexcept
  {
    return AttributeValue(SVGNames::FromAttr()).value_or(DOMString {});
  }

  DOMString SVGAnimationElement::ToValue() const noexcept
  {
    return AttributeValue(SVGNames::ToAttr()).value_or(DOMString {});
  }

  DOMString SVGAnimationElement::ByValue() const noexcept
  {
    return AttributeValue(SVGNames::ByAttr()).value_or(DOMString {});
  }

  void SVGAnimationElement::StartedActiveInterval() noexcept
  {
    _animationValid = HasValidAttributeType() && StartAnimationValues();
  }

  bool SVGAnimationElement::StartAnimationValues() noexcept
  {
    auto mode = GetAnimationMode();
    auto calcMode = GetCalcMode();
    bool hasKeyPoints = AttributeValue(SVGNames::KeyPointsAttr()).has_value();
    bool hasKeyTimes = AttributeValue(SVGNames::KeyTimesAttr()).has_value();
    const auto &keyTimes = ActiveKeyTimes();

    // Each key point needs a key time.
    if (mode == svg::AnimationMode::None || (hasKeyPoints && _keyPoints.size() != _keyTimes.size()))
    {
      return false;
    }

    // Each interval needs a spline.
    if (calcMode == svg::CalcMode::Spline)
    {
      auto splines = _keySplines.size();
      if (!splines || (hasKeyPoints && _keyPoints.size() - 1 != splines)
          || (mode == svg::AnimationMode::Values && _values.size() - 1 != splines)
          || (hasKeyTimes && keyTimes.size() - 1 != splines))
      {
        return false;
      }
    }

    switch (mode)
    {
      case svg::AnimationMode::FromTo:
      case svg::AnimationMode::FromBy:
      case svg::AnimationMode::To:
      case svg::AnimationMode::By:
      {
        if (hasKeyPoints && hasKeyTimes
            && (keyTimes.size() < 2 || keyTimes.back() != 1 || keyTimes.size() != _keyPoints.size()))
        {
          return false;
        }
        // A to or by animation's from value is the underlying value, found as it animates.
        if (mode == svg::AnimationMode::FromTo || mode == svg::AnimationMode::To)
        {
          return SetFromAndToValues(mode == svg::AnimationMode::To ? DOMString {} : FromValue(), ToValue());
        }
        return SetFromAndByValues(mode == svg::AnimationMode::By ? DOMString {} : FromValue(), ByValue());
      }
      case svg::AnimationMode::Values:
      {
        // keyTimes (unless paced) has a time for each value and ends at 1 (unless discrete); keyPoints has a
        // point for each key time; spline has a spline for each interval.
        bool valid = !_values.empty()
                     && (calcMode == svg::CalcMode::Paced || !hasKeyTimes || hasKeyPoints
                         || _values.size() == keyTimes.size())
                     && (calcMode == svg::CalcMode::Discrete || keyTimes.empty() || keyTimes.back() == 1)
                     && (calcMode != svg::CalcMode::Spline
                         || (!_keySplines.empty() && _keySplines.size() == _values.size() - 1)
                         || _keySplines.size() == _keyPoints.size() - 1)
                     && (!hasKeyPoints || (keyTimes.size() > 1 && keyTimes.size() == _keyPoints.size()));
        if (!valid || !SetToAtEndOfDurationValue(_values.back()))
        {
          return false;
        }
        if (calcMode == svg::CalcMode::Paced)
        {
          ComputePacedKeyTimes();
        }
        return true;
      }
      case svg::AnimationMode::Path:
      {
        return !hasKeyPoints || (keyTimes.size() > 1 && keyTimes.size() == _keyPoints.size());
      }
      case svg::AnimationMode::None: break;
    }
    return false;
  }

  void SVGAnimationElement::UpdateAnimation(float percent, uint32 repeatCount) noexcept
  {
    if (!_animationValid)
    {
      return;
    }

    auto mode = GetAnimationMode();
    auto calcMode = GetCalcMode();
    float progress = percent;
    if (mode == svg::AnimationMode::Values)
    {
      // The subclass takes the two values the time is between when they change.
      auto interval = ValuesIntervalAt(percent);
      if (interval.From != _lastFrom || interval.To != _lastTo)
      {
        _animationValid = SetFromAndToValues(interval.From, interval.To);
        if (!_animationValid)
        {
          return;
        }
        _lastFrom = interval.From;
        _lastTo = interval.To;
      }
      progress = interval.Progress;
    }
    else if (!_keyPoints.empty() && (calcMode != svg::CalcMode::Paced || mode == svg::AnimationMode::Path))
    {
      progress = KeyPointAt(percent);
    }
    else if (_keyPoints.empty() && calcMode == svg::CalcMode::Spline && ActiveKeyTimes().size() > 1)
    {
      progress = SplineProgress(percent, KeyTimeIndexAt(percent));
    }
    else if ((mode == svg::AnimationMode::FromTo || mode == svg::AnimationMode::To)
             && calcMode == svg::CalcMode::Discrete && ActiveKeyTimes().size() == 2)
    {
      // Discrete from-to animation jumps to the to value at the second key time.
      progress = percent > ActiveKeyTimes()[1] ? 1.0f : 0.0f;
    }
    CalculateAnimatedValue(progress, repeatCount);
  }

  const List<float> &SVGAnimationElement::ActiveKeyTimes() const noexcept
  {
    return GetCalcMode() == svg::CalcMode::Paced && GetAnimationMode() != svg::AnimationMode::Path
             ? _pacedKeyTimes
             : _keyTimes;
  }

  void SVGAnimationElement::ComputePacedKeyTimes() noexcept
  {
    // Each value's key time is the distance to it along the values, as a fraction of the total; with a
    // distance that isn't defined, the key times are left as they were.
    krys_debug_assert(GetCalcMode() == svg::CalcMode::Paced
                      && GetAnimationMode() == svg::AnimationMode::Values);
    if (_values.size() < 2)
    {
      return;
    }
    _pacedKeyTimes.clear();
    List<float> times {0};
    float total = 0;
    for (size_t i = 0; i + 1 < _values.size(); ++i)
    {
      auto distance = CalculateDistance(_values[i], _values[i + 1]);
      if (!distance)
      {
        return;
      }
      total += *distance;
      times.push_back(total);
    }
    if (!std::isfinite(total) || !total)
    {
      return;
    }
    for (auto &time : times)
    {
      time /= total;
    }
    times.back() = 1;
    _pacedKeyTimes = krys::move(times);
  }

  uint32 SVGAnimationElement::KeyTimeIndexAt(float percent) const noexcept
  {
    // Linear and spline animation never reach past the last key time, 1, so it isn't checked.
    const auto &keyTimes = ActiveKeyTimes();
    auto count = static_cast<uint32>(keyTimes.size());
    if (count && GetCalcMode() != svg::CalcMode::Discrete)
    {
      --count;
    }
    uint32 index = 1;
    while (index < count && keyTimes[index] <= percent)
    {
      ++index;
    }
    return index - 1;
  }

  float SVGAnimationElement::SplineProgress(float progress, uint32 index) const noexcept
  {
    // Solved to a precision that suits the duration (or 100s when it's indefinite).
    krys_debug_assert(GetCalcMode() == svg::CalcMode::Spline);
    krys_assert(index < _keySplines.size());
    auto duration = SimpleDuration();
    double seconds = duration.IsFinite() ? duration.Value() : 100.0;
    return static_cast<float>(_keySplines[index].Solve(progress, 1 / (200 * seconds)));
  }

  float SVGAnimationElement::KeyPointAt(float percent) const noexcept
  {
    krys_debug_assert(!_keyPoints.empty() && _keyTimes.size() > 1 && _keyPoints.size() == _keyTimes.size());
    if (percent == 1)
    {
      return _keyPoints.back();
    }
    auto index = KeyTimeIndexAt(percent);
    auto from = _keyPoints[index];
    if (GetCalcMode() == svg::CalcMode::Discrete)
    {
      return from;
    }
    krys_debug_assert(index + 1 < _keyTimes.size());
    auto progress = (percent - _keyTimes[index]) / (_keyTimes[index + 1] - _keyTimes[index]);
    if (GetCalcMode() == svg::CalcMode::Spline)
    {
      progress = SplineProgress(progress, index);
    }
    return from + (_keyPoints[index + 1] - from) * progress;
  }

  auto SVGAnimationElement::ValuesIntervalAt(float percent) const noexcept -> ValuesInterval
  {
    auto count = static_cast<uint32>(_values.size());
    krys_debug_assert(_animationValid && count);

    // At the end, or with one value, it's the last value.
    if (percent == 1 || count == 1)
    {
      return {_values.back(), _values.back(), 1};
    }

    // With key points, the point says where along the values the animation is.
    auto calcMode = AnimatesDiscreteValues() ? svg::CalcMode::Discrete : GetCalcMode();
    if (!_keyPoints.empty() && calcMode != svg::CalcMode::Paced)
    {
      auto point = KeyPointAt(percent);
      auto index = point == 1 ? count - 2 : static_cast<uint32>(point * static_cast<float>(count - 1));
      return {_values[index], _values[index + 1], point};
    }

    const auto &keyTimes = ActiveKeyTimes();
    auto keyTimesCount = static_cast<uint32>(keyTimes.size());
    krys_debug_assert(!keyTimesCount || (keyTimesCount == count && keyTimes[0] == 0));
    auto index = KeyTimeIndexAt(percent);

    // Discrete animation holds each value; without key times, for an equal share of the duration.
    if (calcMode == svg::CalcMode::Discrete)
    {
      if (!keyTimesCount)
      {
        index = static_cast<uint32>(percent * static_cast<float>(count));
      }
      return {_values[index], _values[index], 0};
    }

    // Otherwise it's between two values; without key times, the intervals are equal.
    float begin = 0;
    float end = 0;
    if (keyTimesCount)
    {
      begin = keyTimes[index];
      end = keyTimes[index + 1];
    }
    else
    {
      index = static_cast<uint32>(std::floor(percent * static_cast<float>(count - 1)));
      begin = static_cast<float>(index) / static_cast<float>(count - 1);
      end = static_cast<float>(index + 1) / static_cast<float>(count - 1);
    }
    if (index == count - 1)
    {
      --index;
    }
    krys_debug_assert(end > begin);
    auto progress = (percent - begin) / (end - begin);
    if (calcMode == svg::CalcMode::Spline)
    {
      krys_debug_assert(_keySplines.size() == count - 1);
      progress = SplineProgress(progress, index);
    }
    return {_values[index], _values[index + 1], progress};
  }
}
