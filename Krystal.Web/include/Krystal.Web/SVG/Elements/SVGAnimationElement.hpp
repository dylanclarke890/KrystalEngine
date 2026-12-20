#pragma once

#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/UnitBezier.hpp"
#include "Krystal.Web/DOM/Types/ExceptionOr.hpp"
#include "Krystal.Web/SVG/Animation/SVGSMILElement.hpp"
#include "Krystal.Web/SVG/Properties/AttributeAnimator.hpp"
#include "Krystal.Web/SVG/SVGTests.hpp"

namespace krys::web
{
  /// @brief An animation element: a timed element that interpolates its target's value over each simple
  /// duration, from `values` or `from`, `to` and `by`, timed by `calcMode`, `keyTimes`, `keySplines` and (for
  /// `<animateMotion>`) `keyPoints`.
  /// @see https://svgwg.org/specs/animations/#InterfaceSVGAnimationElement
  class SVGAnimationElement : public SVGSMILElement, public SVGTests
  {
    KRYS_OVERRIDE_DELETE_FOR_CHECKED_PTR(SVGAnimationElement);

  public:
    /// @brief The `attributeType`: whether the target attribute is a CSS property, an XML attribute, or
    /// either.
    /// @see https://svgwg.org/specs/animations/#AttributeTypeAttribute
    enum class AttributeType : uint8
    {
      CSS,
      XML,
      Auto,
    };

  private:
    // The interval of the simple duration a value or key point applies over, and the progress through it.
    struct ValuesInterval
    {
      DOMString From;
      DOMString To;
      float Progress {0};
    };

    AttributeType _attributeType {AttributeType::Auto};
    svg::CalcMode _calcMode {svg::CalcMode::Linear};
    svg::AnimationMode _animationMode {svg::AnimationMode::None};
    List<DOMString> _values;
    List<float> _keyTimes;
    // The key times paced animation spaces out by the values' distances.
    List<float> _pacedKeyTimes;
    List<float> _keyPoints;
    List<UnitBezier> _keySplines;
    // Whether the attributes make an animation that can run, checked when the interval starts.
    bool _animationValid {false};
    // The values last handed to the subclass in a values animation.
    Maybe<DOMString> _lastFrom;
    Maybe<DOMString> _lastTo;

  public:
#pragma region SVGAnimationElement

    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__onbegin
    KRYS_DECLARE_EVENT_HANDLER(Begin, u8"beginEvent")

    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__onend
    KRYS_DECLARE_EVENT_HANDLER(End, u8"endEvent")

    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__onrepeat
    KRYS_DECLARE_EVENT_HANDLER(Repeat, u8"repeatEvent")

    /// @brief The begin time, in seconds, of the current interval, whether or not it has begun; an
    /// `InvalidStateError` without one.
    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__getStartTime
    KRYS_NODISCARD ExceptionOr<float> GetStartTime() const noexcept;

    /// @brief The current time in seconds, relative to the time container's zero.
    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__getCurrentTime
    KRYS_NODISCARD float GetCurrentTime() const noexcept;

    /// @brief The simple duration in seconds; a `NotSupportedError` when it isn't determined.
    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__getSimpleDuration
    KRYS_NODISCARD ExceptionOr<float> GetSimpleDuration() const noexcept;

    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__beginElement
    void BeginElement() noexcept
    {
      BeginElementAt(0);
    }

    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__beginElementAt
    void BeginElementAt(float offset) noexcept;

    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__endElement
    void EndElement() noexcept
    {
      EndElementAt(0);
    }

    /// @see https://svgwg.org/specs/animations/#__svg__SVGAnimationElement__endElementAt
    void EndElementAt(float offset) noexcept;

#pragma endregion

    /// @brief Whether @p attributeName on @p targetElement is an animated CSS property.
    KRYS_NODISCARD static bool IsTargetAttributeCSSProperty(SVGElement *targetElement,
                                                            const QualifiedName &attributeName) noexcept;

    /// @brief Whether the animation adds to the underlying value: `additive="sum"`, or a by animation.
    KRYS_NODISCARD bool IsAdditive() const noexcept override;

    /// @brief Whether each repeat builds on the last: `accumulate="sum"`, except in a to animation.
    KRYS_NODISCARD bool IsAccumulated() const noexcept;

    KRYS_NODISCARD svg::AnimationMode GetAnimationMode() const noexcept
    {
      return _animationMode;
    }

    KRYS_NODISCARD svg::CalcMode GetCalcMode() const noexcept
    {
      return _calcMode;
    }

    KRYS_NODISCARD AttributeType GetAttributeType() const noexcept
    {
      return _attributeType;
    }

    /// @brief Animates one number from @p from to @p to at @p progress into @p animated, accumulating @p
    /// toAtEndOfDuration for each of @p repeatCount repeats and adding to @p animated when additive.
    void AnimateAdditiveNumber(float progress, uint32 repeatCount, float from, float to,
                               float toAtEndOfDuration, float &animated) const noexcept;

    using PropertyRegistry = svg::PropertyOwnerRegistry<SVGAnimationElement, SVGElement, SVGTests>;

  protected:
    SVGAnimationElement(Document &document, svg::ElementInterface interface) noexcept;

    void AttributeChanged(const QualifiedName &name, Maybe<DOMStringView> oldValue,
                          Maybe<DOMStringView> value) noexcept override;

    void SVGAttributeChanged(const QualifiedName &attributeName) noexcept override;

    void SetAttributeName(const QualifiedName &) noexcept override
    {
    }

    /// @brief Forgets the values handed to the subclass, so the next frame sets them again.
    virtual void ResetAnimation() noexcept;

    /// @brief Sets the animation mode from `values`, `from`, `to` and `by`.
    /// @see https://www.w3.org/TR/2001/REC-smil-animation-20010904/#AnimFuncValues
    virtual void UpdateAnimationMode() noexcept;

    void SetAnimationMode(svg::AnimationMode animationMode) noexcept
    {
      _animationMode = animationMode;
    }

    void SetCalcMode(svg::CalcMode calcMode) noexcept
    {
      _calcMode = calcMode;
    }

    void StartedActiveInterval() noexcept override;

    void UpdateAnimation(float percent, uint32 repeatCount) noexcept override;

  private:
    KRYS_NODISCARD bool IsSVGAnimationElement() const noexcept final
    {
      return true;
    }

    void AnimationAttributeChanged() noexcept override;

    // Takes the values to interpolate between; false if they can't be animated.
    virtual bool SetFromAndToValues(DOMStringView fromString, DOMStringView toString) noexcept = 0;

    virtual bool SetFromAndByValues(DOMStringView fromString, DOMStringView byString) noexcept = 0;

    virtual bool SetToAtEndOfDurationValue(DOMStringView toAtEndOfDurationString) noexcept = 0;

    // Sets the target's animated value at @p progress through the values taken.
    virtual void CalculateAnimatedValue(float progress, uint32 repeatCount) noexcept = 0;

    // Whether the target's value can't be interpolated, so a values animation is discrete whatever calcMode
    // is.
    KRYS_NODISCARD virtual bool AnimatesDiscreteValues() const noexcept
    {
      return false;
    }

    // The distance between two values, for paced animation; null when it isn't defined.
    KRYS_NODISCARD virtual Maybe<float> CalculateDistance(DOMStringView fromString,
                                                          DOMStringView toString) noexcept = 0;

    // Whether the attributes make an animation that can run; takes its values if so.
    KRYS_NODISCARD bool StartAnimationValues() noexcept;

    // The key times in effect: the values' paced ones, or the keyTimes attribute's.
    KRYS_NODISCARD const List<float> &ActiveKeyTimes() const noexcept;

    // Spaces the key times out by the distances between the values.
    void ComputePacedKeyTimes() noexcept;

    // The index of the key time interval @p percent is in.
    KRYS_NODISCARD uint32 KeyTimeIndexAt(float percent) const noexcept;

    // @p progress through the key spline @p index.
    KRYS_NODISCARD float SplineProgress(float progress, uint32 index) const noexcept;

    // The key point at @p percent: how far along the values or path the animation is.
    KRYS_NODISCARD float KeyPointAt(float percent) const noexcept;

    // The values @p percent is between, and the progress between them.
    KRYS_NODISCARD ValuesInterval ValuesIntervalAt(float percent) const noexcept;

    KRYS_NODISCARD DOMString FromValue() const noexcept;

    KRYS_NODISCARD DOMString ToValue() const noexcept;

    KRYS_NODISCARD DOMString ByValue() const noexcept;
  };
}

KRYS_SPECIALIZE_TYPE_CAST_TRAITS_BEGIN(krys::web::SVGAnimationElement)
  KRYS_NODISCARD static bool IsType(const krys::web::SVGElement &element) noexcept
  {
    return element.IsSVGAnimationElement();
  }

  KRYS_NODISCARD static bool IsType(const krys::web::Node &node) noexcept
  {
    auto *svgElement = krys::DynamicDowncast<krys::web::SVGElement>(node);
    return svgElement && IsType(*svgElement);
  }
KRYS_SPECIALIZE_TYPE_CAST_TRAITS_END();
