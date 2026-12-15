#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/NTTPMaybe.hpp"
#include "Krystal.Core/Types/NTTPString.hpp"
#include "Krystal.Web/DOM/Nodes/Algorithms/ElementAlgorithms.hpp"
#include "Krystal.Web/DOM/Nodes/Attr.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/DOM/Types/USVString.hpp"
#include "Krystal.Web/HTML/Attributes/EnumeratedAttributes.hpp"
#include "Krystal.Web/HTML/CustomElements/ElementInternals.hpp"
#include "Krystal.Web/HTML/Elements/HTMLElement.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/Numbers.hpp"
#include "Krystal.Web/HTML/Microsyntaxes/ParserIdioms.hpp"
#include <charconv>
#include <limits>

namespace krys::web::html
{
  template <typename T>
  concept ReflectTarget = DerivedFrom<T, Element> || SameType<T, ElementInternals>;

  template <typename T>
  concept ReflectTypeDOMString = SameAsAnyOf<T, DOMString, Maybe<DOMString>>;

  template <typename T>
  concept ReflectUrlType = SameAsAnyOf<T, USVString>;

  // NOTE: `Element?` and `FrozenArray<Element>?` attributes reflect through their target's
  // `ElementForAttributeInternal` and `ElementsForAttributeInternal`. DOMTokenList is also a possible type
  // for reflection but it just consists of returning a DOMTokenList, would be harder to handle here.
  template <typename T>
  concept ReflectType =
    ReflectTypeDOMString<T> || ReflectUrlType<T> || SameAsAnyOf<T, bool, int32, uint32, double>;

  template <typename T>
  concept ReflectNonNegativeType = SameAsAnyOf<T, int32>;

  template <typename T>
  concept ReflectPositiveType = SameAsAnyOf<T, double, uint32>;

  template <typename T>
  concept ReflectPositiveWithFallbackType = ReflectPositiveType<T>;

  template <typename T>
  concept ReflectDefaultGetterType = SameAsAnyOf<T, double, int32, uint32>;

  template <typename T>
  concept ReflectDefaultSetterType = SameAsAnyOf<T, uint32>;

  template <typename T>
  concept ReflectRangeType = SameAsAnyOf<T, uint32>;

  template <ReflectRangeType T>
  struct ReflectRange
  {
    int32 ClampedMin {0};
    int32 ClampedMax {0};
  };

  /// @brief The value a reflected numeric attribute takes when it's missing or invalid: IDL's
  /// `[ReflectDefault]`.
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  template <Number T>
  struct ReflectDefault
  {
    T Value {};

    constexpr ReflectDefault() noexcept = default;

    explicit constexpr ReflectDefault(T value) noexcept : Value(value)
    {
    }
  };

  namespace detail
  {
    template <typename T>
    using MaybeReflectDefault = NTTPMaybe<ReflectDefault<T>>;

    template <typename T>
    using MaybeReflectRange = NTTPMaybe<ReflectRange<T>>;

    template <typename T>
    constexpr inline MaybeReflectDefault<T> NoDefaultValue = {};

    template <typename T>
    constexpr inline MaybeReflectRange<T> NoRange = {};

    enum class OnlyNonNegativeNumbers : bool
    {
      No,
      Yes,
    };

    enum class OnlyPositiveNumbers : bool
    {
      No,
      Yes,
    };

    enum class OnlyPositiveNumbersWithFallback : bool
    {
      No,
      Yes,
    };

    enum class TreatedAsUrl : bool
    {
      No,
      Yes,
    };

    template <typename T>
    using reflect_get_return_t = conditional_t<SameType<T, DOMString>, Maybe<DOMString>, T>;

    template <typename T, OnlyNonNegativeNumbers OnlyNonNegative, OnlyPositiveNumbers OnlyPositive>
    using reflect_set_return_t =
      conditional_t<(SameType<T, int32> && OnlyNonNegative == OnlyNonNegativeNumbers::Yes)
                      || (SameType<T, uint32> && OnlyPositive == OnlyPositiveNumbers::Yes),
                    ExceptionOr<void>, void>;

    /// @brief @p value as the shortest valid integer.
    KRYS_NODISCARD inline DOMString IntegerToString(int64 value) noexcept
    {
      char buffer[24];
      auto end = std::to_chars(buffer, buffer + sizeof(buffer), value).ptr;
      return DOMString(DOMStringView(reinterpret_cast<const char8 *>(buffer), end - buffer));
    }

#pragma region Element ReflectTarget

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#get-the-element
    KRYS_NODISCARD inline Element *GetElement(Element &element) noexcept
    {
      return &element;
    }

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#get-the-content-attribute
    KRYS_NODISCARD inline Maybe<DOMString> GetContentAttribute(const Element &element,
                                                               DOMStringView name) noexcept
    {
      for (const auto &attribute : element.AttributeList())
      {
        if (attribute->NamespaceURI() == null && attribute->LocalName() == name)
        {
          return attribute->Value();
        }
      }

      return null;
    }

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#set-the-content-attribute
    inline void SetContentAttribute(Element &element, DOMStringAtom name, DOMString value) noexcept
    {
      dom::ElementAlgorithms::SetAttributeValue(element, krys::move(name), krys::move(value));
    }

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#delete-the-content-attribute
    inline void DeleteContentAttribute(Element &element, DOMStringAtom name) noexcept
    {
      dom::ElementAlgorithms::RemoveAttributeByNamespace(null, krys::move(name), element);
    }

#pragma endregion

#pragma region ElementInternals ReflectTarget

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#get-the-element
    KRYS_NODISCARD inline HTMLElement *GetElement(ElementInternals &internals) noexcept
    {
      return internals.TargetElement();
    }

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#get-the-content-attribute
    KRYS_NODISCARD inline Maybe<DOMString> GetContentAttribute(const ElementInternals &internals,
                                                               DOMStringView name) noexcept
    {
      // The target element's internal content attribute map's value for the name, if it has one.
      return internals.InternalContentAttribute(DOMStringAtom(name));
    }

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#set-the-content-attribute
    inline void SetContentAttribute(ElementInternals &internals, DOMStringAtom name, DOMString value) noexcept
    {
      // The target element's internal content attribute map's value for the name.
      internals.SetInternalContentAttribute(krys::move(name), krys::move(value));
    }

    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#delete-the-content-attribute
    inline void DeleteContentAttribute(ElementInternals &internals, DOMStringAtom name) noexcept
    {
      // Removed from the target element's internal content attribute map.
      internals.RemoveInternalContentAttribute(krys::move(name));
    }

#pragma endregion

#pragma region ReflectDOMString

    /// @brief Helper for getting reflected content attributes for 'DOMString/DOMString?' types: steps 1, 2,
    /// 5 and 6 of the `DOMString` getter, and 1, 2 and 5 of the `DOMString?` one, with null for the empty
    /// string (the caller's `value_or`). Enumerated attributes limited to only known values (steps 3 and 4)
    /// are `ReflectEnumerated`.
    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#limited-to-only-known-values
    template <ReflectTarget Target>
    KRYS_NODISCARD Maybe<DOMString> ReflectDOMString(const Target &target, DOMStringView name) noexcept
    {
      // 1. Let element be the result of running this's get the element.
      // 2. Let contentAttributeValue be the result of running this's get the content attribute.
      // 5. If contentAttributeValue is null, then return the empty string. (DOMString only.)
      // 6. Return contentAttributeValue.
      return GetContentAttribute(target, name);
    }

    /// @brief Helper for setting reflected content attributes with 'DOMString?' type.
    template <ReflectTarget Target>
    void ReflectDOMString(Target &target, const DOMStringAtom &name, Maybe<DOMString> value) noexcept
    {
      // 1. If the given value is null, then run this's delete the content attribute.
      if (!value.has_value())
      {
        DeleteContentAttribute(target, name);
      }
      // 2. Otherwise, run this's set the content attribute with the given value.
      else
      {
        SetContentAttribute(target, name, krys::move(*value));
      }
    }

    /// @brief Helper for setting reflected content attributes with 'DOMString' type.
    template <ReflectTarget Target>
    void ReflectDOMString(Target &target, DOMStringAtom name, DOMString value) noexcept
    {
      // The setter steps are to run this's set the content attribute with the given value.
      SetContentAttribute(target, krys::move(name), krys::move(value));
    }

#pragma endregion

#pragma region ReflectUSVString

    /// @brief Helper for getting reflected content attributes with 'USVString' type: the content
    /// attribute's value, or the empty string if it's absent. A URL is completed against the node document's
    /// base URL, unless it doesn't parse.
    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#treated-as-a-url
    template <TreatedAsUrl AsUrl, ReflectTarget Target>
    KRYS_NODISCARD USVString ReflectUSVString(const Target &target, DOMStringView name) noexcept
    {
      // 1. Let element be the result of running this's get the element.
      // 2. Let contentAttributeValue be the result of running this's get the content attribute.
      auto contentAttributeValue = GetContentAttribute(target, name);

      // 3. If the reflected IDL attribute is treated as a URL:
      // 3a. If contentAttributeValue is null, then return the empty string.
      // (Without a URL, a null value is the empty string too.)
      if (!contentAttributeValue)
      {
        return {};
      }

      if constexpr (AsUrl == TreatedAsUrl::Yes)
      {
        // 3b. Let urlString be the result of encoding-parsing-and-serializing a URL given
        //     contentAttributeValue, relative to element's node document.
        // 3c. If urlString is not failure, then return urlString.
        if (auto url = target.NodeDocument().CompleteUrl(*contentAttributeValue); url.IsValid())
        {
          return USVString(url.String());
        }
      }

      // 4. Return contentAttributeValue, converted to a scalar value string.
      // (UTF-8 strings are scalar value strings.)
      return USVString(krys::move(*contentAttributeValue));
    }

    /// @brief Helper for setting reflected content attributes with 'USVString' type.
    template <TreatedAsUrl AsUrl, ReflectTarget Target>
    void ReflectUSVString(Target &target, DOMStringAtom name, USVString value) noexcept
    {
      // The setter steps are to run this's set the content attribute with the given value.
      SetContentAttribute(target, krys::move(name), krys::move(value));
    }

#pragma endregion

#pragma region ReflectBool

    /// @brief Helper for getting reflected content attributes with 'bool' type: a boolean attribute is true
    /// when it's present, whatever its value.
    /// @see https://html.spec.whatwg.org/multipage/common-microsyntaxes.html#boolean-attribute
    template <ReflectTarget Target>
    KRYS_NODISCARD bool ReflectBool(const Target &target, DOMStringView name) noexcept
    {
      // 1. Let contentAttributeValue be the result of running this's get the content attribute.
      // 2. If contentAttributeValue is null, then return false.
      // 3. Return true.
      return GetContentAttribute(target, name).has_value();
    }

    /// @brief Helper for setting reflected content attributes with 'bool' type.
    template <ReflectTarget Target>
    void ReflectBool(Target &target, const DOMStringAtom &name, bool value) noexcept
    {
      // 1. If the given value is false, then run this's delete the content attribute.
      if (!value)
      {
        DeleteContentAttribute(target, name);
      }
      // 2. If the given value is true, then run this's set the content attribute with the empty string.
      else
      {
        SetContentAttribute(target, name, DOMString {});
      }
    }

#pragma endregion

#pragma region ReflectLong

    /// @brief Helper for getting reflected content attributes with 'long' type.
    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#default-value
    template <OnlyNonNegativeNumbers OnlyNonNegative, MaybeReflectDefault<int32> DefaultValue,
              ReflectTarget Target>
    KRYS_NODISCARD int32 ReflectLong(const Target &target, DOMStringView name) noexcept
    {
      // 1. Let contentAttributeValue be the result of running this's get the content attribute.
      auto contentAttributeValue = GetContentAttribute(target, name);

      // 2. If contentAttributeValue is not null:
      if (contentAttributeValue.has_value())
      {
        // 2a. Let parsedValue be the result of integer parsing contentAttributeValue if the reflected IDL
        //     attribute is not limited to only non-negative numbers; otherwise the result of non-negative
        //     integer parsing contentAttributeValue.
        auto parsedValue = [&]() -> MicroParserResult<int64>
        {
          if constexpr (OnlyNonNegative == OnlyNonNegativeNumbers::Yes)
          {
            auto nonNegative = Numbers::ParseNonNegativeInteger(*contentAttributeValue);
            return {.Value = static_cast<int64>(nonNegative.Value), .Error = nonNegative.Error};
          }
          else
          {
            return Numbers::ParseInteger(*contentAttributeValue);
          }
        }();

        // 2b. If parsedValue is not an error and is within the long range, then return parsedValue.
        if (parsedValue.Success() && parsedValue.Value >= std::numeric_limits<int32>::min()
            && parsedValue.Value <= std::numeric_limits<int32>::max())
        {
          return static_cast<int32>(parsedValue.Value);
        }
      }

      // 3. If the reflected IDL attribute has a default value, then return defaultValue.
      if constexpr (DefaultValue)
      {
        return (*DefaultValue).Value;
      }

      // 4. If the reflected IDL attribute is limited to only non-negative numbers, then return −1.
      else if constexpr (OnlyNonNegative == OnlyNonNegativeNumbers::Yes)
      {
        return -1;
      }

      // 5. Return 0.
      return 0;
    }

    /// @brief Helper for setting reflected content attributes with 'long' type.
    template <OnlyNonNegativeNumbers OnlyNonNegative, ReflectTarget Target>
    KRYS_NODISCARD reflect_set_return_t<int32, OnlyNonNegative, OnlyPositiveNumbers::No>
      ReflectLong(Target &target, DOMStringAtom name, int32 value) noexcept
    {
      // 1. If the reflected IDL attribute is limited to only non-negative numbers and the given value is
      //    negative, then throw an "IndexSizeError" DOMException.
      if constexpr (OnlyNonNegative == OnlyNonNegativeNumbers::Yes)
      {
        if (value < 0)
        {
          return ExceptionCode::IndexSizeError;
        }
      }

      // 2. Run this's set the content attribute with the given value converted to the shortest possible
      //    string representing the number as a valid integer.
      SetContentAttribute(target, krys::move(name), IntegerToString(value));

      if constexpr (OnlyNonNegative == OnlyNonNegativeNumbers::Yes)
      {
        return {};
      }
    }

#pragma endregion

#pragma region ReflectUnsignedLong

    constexpr inline int32 MaxUnsignedLongValue {2'147'483'647};

    /// @brief Helper for getting reflected content attributes with 'unsigned long' type.
    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#clamped-to-the-range
    template <OnlyPositiveNumbers OnlyPositive, OnlyPositiveNumbersWithFallback OnlyPositiveWithFallback,
              MaybeReflectDefault<uint32> DefaultValue, MaybeReflectRange<uint32> Range, ReflectTarget Target>
    KRYS_NODISCARD uint32 ReflectUnsignedLong(const Target &target, DOMStringView name) noexcept
    {
      static_assert(!(OnlyPositive == OnlyPositiveNumbers::Yes
                      && OnlyPositiveWithFallback == OnlyPositiveNumbersWithFallback::Yes),
                    "Cannot be both 'OnlyPositive' and 'OnlyPositiveWithFallback'.");

      // 1. Let contentAttributeValue be the result of running this's get the content attribute.
      auto contentAttributeValue = GetContentAttribute(target, name);

      // 2. Let minimum be 0.
      uint64 minimum = 0u;

      // 3. If the reflected IDL attribute is limited to only positive numbers or limited to only positive
      //    numbers with fallback, then set minimum to 1.
      if constexpr (OnlyPositive == OnlyPositiveNumbers::Yes
                    || OnlyPositiveWithFallback == OnlyPositiveNumbersWithFallback::Yes)
      {
        minimum = 1u;
      }

      // 4. If the reflected IDL attribute is clamped to the range, then set minimum to clampedMin.
      if constexpr (Range)
      {
        minimum = (*Range).ClampedMin;
      }

      // 5. Let maximum be 2147483647 if the reflected IDL attribute is not clamped to the range; otherwise
      //    clampedMax.
      uint64 maximum = MaxUnsignedLongValue;
      if constexpr (Range)
      {
        maximum = (*Range).ClampedMax;
      }

      // 6. If contentAttributeValue is not null:
      if (contentAttributeValue.has_value())
      {
        // 6a. Let parsedValue be the result of non-negative integer parsing contentAttributeValue.
        auto parsedValue = Numbers::ParseNonNegativeInteger(*contentAttributeValue);

        // 6b. If parsedValue is not an error and is in the range minimum to maximum, inclusive, then return
        //     parsedValue.
        if (parsedValue.Success() && parsedValue >= minimum && parsedValue <= maximum)
        {
          return static_cast<uint32>(parsedValue.Value);
        }

        // 6c. If parsedValue is not an error and the reflected IDL attribute is clamped to the range:
        // An integer too large for int64 is past the maximum too.
        if constexpr (Range)
        {
          if (parsedValue.Success() || parsedValue.Error == MicroParserError::OutOfRange)
          {
            // 6c.i. If parsedValue is less than minimum, then return minimum.
            // 6c.ii. Return maximum.
            return static_cast<uint32>(parsedValue < minimum ? minimum : maximum);
          }
        }
      }

      // 7. If the reflected IDL attribute has a default value, then return defaultValue.
      if constexpr (DefaultValue)
      {
        return (*DefaultValue).Value;
      }
      // 8. Return minimum.
      else
      {
        return static_cast<uint32>(minimum);
      }
    }

    /// @brief Helper for setting reflected content attributes with 'unsigned long' type.
    template <OnlyPositiveNumbers OnlyPositive, OnlyPositiveNumbersWithFallback OnlyPositiveWithFallback,
              MaybeReflectDefault<uint32> DefaultValue, ReflectTarget Target>
    KRYS_NODISCARD conditional_t<OnlyPositive == OnlyPositiveNumbers::Yes, ExceptionOr<void>, void>
      ReflectUnsignedLong(Target &target, DOMStringAtom name, uint32 value) noexcept
    {
      static_assert(!(OnlyPositive == OnlyPositiveNumbers::Yes
                      && OnlyPositiveWithFallback == OnlyPositiveNumbersWithFallback::Yes),
                    "Cannot be both 'OnlyPositive' and 'OnlyPositiveWithFallback'.");

      // 1. If the reflected IDL attribute is limited to only positive numbers and the given value is 0, then
      //    throw an "IndexSizeError" DOMException.
      if constexpr (OnlyPositive == OnlyPositiveNumbers::Yes)
      {
        if (value == 0)
        {
          return ExceptionCode::IndexSizeError;
        }
      }

      // 2. Let minimum be 0.
      uint32 minimum = 0u;

      // 3. If the reflected IDL attribute is limited to only positive numbers or limited to only positive
      //    numbers with fallback, then set minimum to 1.
      if constexpr (OnlyPositive == OnlyPositiveNumbers::Yes
                    || OnlyPositiveWithFallback == OnlyPositiveNumbersWithFallback::Yes)
      {
        minimum = 1u;
      }

      // 4. Let newValue be minimum.
      uint32 newValue = minimum;

      // 5. If the reflected IDL attribute has a default value, then set newValue to defaultValue.
      if constexpr (DefaultValue)
      {
        newValue = (*DefaultValue).Value;
      }

      // 6. If the given value is in the range minimum to 2147483647, inclusive, then set newValue to it.
      if (value >= minimum && value <= MaxUnsignedLongValue)
      {
        newValue = value;
      }

      // 7. Run this's set the content attribute with newValue converted to the shortest possible string
      //    representing the number as a valid non-negative integer.
      SetContentAttribute(target, krys::move(name), IntegerToString(newValue));

      if constexpr (OnlyPositive == OnlyPositiveNumbers::Yes)
      {
        return {};
      }
    }

#pragma endregion

#pragma region ReflectDouble

    /// @brief Helper for getting reflected content attributes with 'double' type.
    /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#clamped-to-the-range
    template <OnlyPositiveNumbers OnlyPositive, MaybeReflectDefault<double> DefaultValue,
              ReflectTarget Target>
    KRYS_NODISCARD double ReflectDouble(const Target &target, DOMStringView name) noexcept
    {
      // 1. Let contentAttributeValue be the result of running this's get the content attribute.
      auto contentAttributeValue = GetContentAttribute(target, name);

      // 2. If contentAttributeValue is not null:
      if (contentAttributeValue.has_value())
      {
        // 2a. Let parsedValue be the result of floating-point number parsing contentAttributeValue.
        auto parsedValue = Numbers::ParseFloatingPoint(*contentAttributeValue);
        if (parsedValue.Success())
        {
          // 2b. If parsedValue is not an error and is greater than 0, then return parsedValue.
          // 2c. If parsedValue is not an error and the reflected IDL attribute is not limited to only
          //     positive numbers, then return parsedValue.
          if (OnlyPositive == OnlyPositiveNumbers::No || parsedValue > 0)
          {
            return parsedValue.Value;
          }
        }
      }

      // 3. If the reflected IDL attribute has a default value, then return defaultValue.
      if constexpr (DefaultValue)
      {
        return (*DefaultValue).Value;
      }

      // 4. Return 0.
      return 0;
    }

    /// @brief Helper for setting reflected content attributes with 'double' type.
    template <OnlyPositiveNumbers OnlyPositive, ReflectTarget Target>
    void ReflectDouble(Target &target, DOMStringAtom name, double value) noexcept
    {
      // 1. If the reflected IDL attribute is limited to only positive numbers and the given value is not
      //    greater than 0, then return.
      if constexpr (OnlyPositive == OnlyPositiveNumbers::Yes)
      {
        if (!(value > 0))
        {
          return;
        }
      }

      // 2. Run this's set the content attribute with the given value, converted to the best representation of
      //    the number as a floating-point number.
      SetContentAttribute(target, krys::move(name), SerializeForNumberType(value));
    }

#pragma endregion
  }

  // Reflecting content attributes to IDL attributes and back, one function per IDL extended attribute.
  // Enumerated attributes and attributes that are limited to a set of known values
  // (DOMString/Maybe<DOMString>) are not handled by these and need to be handled separately by the
  // caller. This includes 'missing', 'default' and 'invalid' value handling.
  // https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#reflect

#pragma region Reflect

  /// @brief Represents the `[Reflect]` IDL attribute (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflect
  template <ReflectType TValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> Reflect(const Target &target,
                                                              DOMStringView name) noexcept
  {
    if constexpr (SameAsAnyOf<TValue, DOMString, Maybe<DOMString>>)
    {
      return detail::ReflectDOMString(target, name);
    }
    else if constexpr (SameType<TValue, USVString>)
    {
      return detail::ReflectUSVString<detail::TreatedAsUrl::No>(target, name);
    }
    else if constexpr (SameType<TValue, bool>)
    {
      return detail::ReflectBool(target, name);
    }
    else if constexpr (SameType<TValue, int32>)
    {
      return detail::ReflectLong<detail::OnlyNonNegativeNumbers::No, detail::NoDefaultValue<int32>>(target,
                                                                                                    name);
    }
    else if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::No,
                                         detail::OnlyPositiveNumbersWithFallback::No,
                                         detail::NoDefaultValue<uint32>, detail::NoRange<uint32>>(target,
                                                                                                  name);
    }
    else if constexpr (SameType<TValue, double>)
    {
      return detail::ReflectDouble<detail::OnlyPositiveNumbers::No, detail::NoDefaultValue<double>>(target,
                                                                                                    name);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [Reflect] (getter)");
    }
  }

  /// @brief Represents the `[Reflect]` IDL attribute (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflect
  template <ReflectType TValue, ReflectTarget Target>
  KRYS_NODISCARD
  detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::No, detail::OnlyPositiveNumbers::No>
    Reflect(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>, "Target cannot be const for [Reflect] setter");

    if constexpr (SameAsAnyOf<TValue, DOMString, Maybe<DOMString>>)
    {
      detail::ReflectDOMString(target, krys::move(name), krys::move(value));
    }
    else if constexpr (SameType<TValue, USVString>)
    {
      return detail::ReflectUSVString<detail::TreatedAsUrl::No>(target, krys::move(name), krys::move(value));
    }
    else if constexpr (SameType<TValue, bool>)
    {
      detail::ReflectBool(target, krys::move(name), value);
    }
    else if constexpr (SameType<TValue, int32>)
    {
      detail::ReflectLong<detail::OnlyNonNegativeNumbers::No>(target, krys::move(name), value);
    }
    else if constexpr (SameType<TValue, uint32>)
    {
      detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::No,
                                  detail::OnlyPositiveNumbersWithFallback::No,
                                  detail::NoDefaultValue<uint32>>(target, krys::move(name), value);
    }
    else if constexpr (SameType<TValue, double>)
    {
      detail::ReflectDouble<detail::OnlyPositiveNumbers::No>(target, krys::move(name), value);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [Reflect] (setter)");
    }
  }

  /// @brief Represents the `[Reflect][ReflectDefault]` combination of IDL attributes (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflect
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  template <ReflectDefaultGetterType TValue, ReflectDefault<TValue> DefaultValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> Reflect(const Target &target,
                                                              DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, int32>)
    {
      return detail::ReflectLong<detail::OnlyNonNegativeNumbers::No,
                                 detail::MaybeReflectDefault<int32>(DefaultValue)>(target, name);
    }
    else if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<
        detail::OnlyPositiveNumbers::No, detail::OnlyPositiveNumbersWithFallback::No,
        detail::MaybeReflectDefault<uint32>(DefaultValue), detail::NoRange<uint32>>(target, name);
    }
    else if constexpr (SameType<TValue, double>)
    {
      return detail::ReflectDouble<detail::OnlyPositiveNumbers::No,
                                   detail::MaybeReflectDefault<double>(DefaultValue)>(target, name);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [Reflect][ReflectDefault] (getter)");
    }
  }

  /// @brief Represents the `[Reflect][ReflectDefault]` combination of IDL attributes (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflect
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  template <ReflectDefaultSetterType TValue, ReflectDefault<TValue> DefaultValue, ReflectTarget Target>
  KRYS_NODISCARD
  detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::No, detail::OnlyPositiveNumbers::No>
    Reflect(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>, "Target cannot be const for [Reflect][ReflectDefault] setter");

    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::No,
                                         detail::OnlyPositiveNumbersWithFallback::No,
                                         detail::MaybeReflectDefault<uint32>(DefaultValue)>(
        target, krys::move(name), value);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [Reflect][ReflectDefault] (setter)");
    }
  }

  /// @brief Represents the `[Reflect][ReflectRange]` combination of IDL attributes (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflect
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectrange
  template <ReflectRangeType TValue, ReflectRange<TValue> Range, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> Reflect(const Target &target,
                                                              DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<
        detail::OnlyPositiveNumbers::No, detail::OnlyPositiveNumbersWithFallback::No,
        detail::NoDefaultValue<uint32>, detail::MaybeReflectRange<uint32>(Range)>(target, name);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [Reflect][ReflectRange] (getter)");
    }
  }

  /// @brief Represents the `[Reflect][ReflectDefault][ReflectRange]` combination of IDL attributes
  /// (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflect
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectrange
  template <ReflectRangeType TValue, ReflectDefault<TValue> DefaultValue, ReflectRange<TValue> Range,
            ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> Reflect(const Target &target,
                                                              DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<
        detail::OnlyPositiveNumbers::No, detail::OnlyPositiveNumbersWithFallback::No,
        detail::MaybeReflectDefault<uint32>(DefaultValue), detail::MaybeReflectRange<uint32>(Range)>(target,
                                                                                                     name);
    }
    else
    {
      static_assert(DependentFalse<TValue>,
                    "Unknown type for [Reflect][ReflectDefault][ReflectRange] (getter)");
    }
  }

#pragma endregion

#pragma region ReflectEnumerated

  /// @brief Represents the `[Reflect]` IDL attribute (getter) for an enumerated attribute limited to only
  /// known values, whose keywords and defaults are `EnumeratedAttributeTraits<AttributeName, TElement>`.
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#limited-to-only-known-values
  template <NTTPString AttributeName, DerivedFrom<HTMLElement> TElement = HTMLElement,
            ReflectTypeDOMString TValue = DOMString, ReflectTarget Target>
  KRYS_NODISCARD TValue ReflectEnumerated(const Target &target) noexcept
  {
    const DOMStringView name(reinterpret_cast<const char8 *>(AttributeName.Data), AttributeName.Size - 1);

    // Steps 1 to 4 of the `DOMString` getter:
    // 1. Let element be the result of running this's get the element.
    // 2. Let contentAttributeValue be the result of running this's get the content attribute.
    // 3. Let attributeDefinition be the attribute definition of element's content attribute whose namespace
    //    is null and local name is the reflected content attribute name.
    // 4. If attributeDefinition indicates it is an enumerated attribute and the reflected IDL attribute is
    //    defined to be limited to only known values:
    // 4a. If contentAttributeValue does not correspond to any state of attributeDefinition (e.g., it is null
    //     and there is no missing value default), or if it is in a state of attributeDefinition with no
    //     associated keyword value, then return the empty string.
    // 4b. Return the canonical keyword for the state of attributeDefinition that contentAttributeValue
    //     corresponds to.
    // And of the `DOMString?` getter (whose steps 1 to 3 are the same):
    // 4. If attributeDefinition indicates it is an enumerated attribute:
    // 4a. Assert: the reflected IDL attribute is limited to only known values.
    // 4b. Assert: contentAttributeValue corresponds to a state of attributeDefinition. (A state without a
    //     keyword, such as the No Popover state, is no state here.)
    // 4c. If contentAttributeValue corresponds to a state of attributeDefinition with no associated keyword
    //     value, then return null.
    // 4d. Return the canonical keyword for the state of attributeDefinition that contentAttributeValue
    //     corresponds to.
    return EnumeratedAttribute<AttributeName, TElement>::template ResolveCanonicalKeyword<TValue>(
      detail::ReflectDOMString(target, name));
  }

#pragma endregion

#pragma region ReflectSetter

  /// @brief Represents the `[ReflectSetter]` IDL attribute (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectsetter
  template <ReflectType TValue, ReflectTarget Target>
  KRYS_NODISCARD
  detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::No, detail::OnlyPositiveNumbers::No>
    ReflectSetter(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>, "Target cannot be const for [ReflectSetter] setter");

    return Reflect(target, krys::move(name), krys::move(value));
  }

#pragma endregion

#pragma region ReflectUrl

  /// @brief Represents the `[ReflectUrl]` IDL attribute (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflecturl
  template <ReflectUrlType TValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> ReflectUrl(const Target &target,
                                                                 DOMStringView name) noexcept
  {
    return detail::ReflectUSVString<detail::TreatedAsUrl::Yes>(target, name);
  }

  /// @brief Represents the `[ReflectUrl]` IDL attribute (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflecturl
  template <ReflectUrlType TValue, ReflectTarget Target>
  KRYS_NODISCARD
  detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::No, detail::OnlyPositiveNumbers::No>
    ReflectUrl(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>, "Target cannot be const for [ReflectURL] setter");

    return detail::ReflectUSVString<detail::TreatedAsUrl::Yes>(target, krys::move(name), krys::move(value));
  }

#pragma endregion

#pragma region ReflectNonNegative

  /// @brief Represents the `[ReflectNonNegative]` IDL attribute (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectnonnegative
  template <ReflectNonNegativeType TValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> ReflectNonNegative(const Target &target,
                                                                         DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, int32>)
    {
      return detail::ReflectLong<detail::OnlyNonNegativeNumbers::Yes, detail::NoDefaultValue<int32>>(target,
                                                                                                     name);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectNonNegative] (getter)");
    }
  }

  /// @brief Represents the `[ReflectNonNegative]` IDL attribute (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectnonnegative
  template <ReflectNonNegativeType TValue, ReflectTarget Target>
  KRYS_NODISCARD
  detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::Yes, detail::OnlyPositiveNumbers::No>
    ReflectNonNegative(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>, "Target cannot be const for [ReflectNonNegative] setter");

    if constexpr (SameType<TValue, int32>)
    {
      return detail::ReflectLong<detail::OnlyNonNegativeNumbers::Yes>(target, krys::move(name), value);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectNonNegative] (setter)");
    }
  }

  /// @brief Represents the `[ReflectNonNegative][ReflectDefault]` combination of IDL attributes (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectnonnegative
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  template <ReflectNonNegativeType TValue, ReflectDefault<TValue> DefaultValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> ReflectNonNegative(const Target &target,
                                                                         DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, int32>)
    {
      return detail::ReflectLong<detail::OnlyNonNegativeNumbers::Yes,
                                 detail::MaybeReflectDefault<int32>(DefaultValue)>(target, name);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectNonNegative][ReflectDefault] (getter)");
    }
  }

#pragma endregion

#pragma region ReflectPositive

  /// @brief Represents the `[ReflectPositive]` IDL attribute (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectpositive
  template <ReflectPositiveType TValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> ReflectPositive(const Target &target,
                                                                      DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::Yes,
                                         detail::OnlyPositiveNumbersWithFallback::No,
                                         detail::NoDefaultValue<uint32>, detail::NoRange<uint32>>(target,
                                                                                                  name);
    }
    else if constexpr (SameType<TValue, double>)
    {
      return detail::ReflectDouble<detail::OnlyPositiveNumbers::Yes, detail::NoDefaultValue<double>>(target,
                                                                                                     name);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectPositive] (getter)");
    }
  }

  /// @brief Represents the `[ReflectPositive]` IDL attribute (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectpositive
  template <ReflectPositiveType TValue, ReflectTarget Target>
  KRYS_NODISCARD
  detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::No, detail::OnlyPositiveNumbers::Yes>
    ReflectPositive(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>, "Target cannot be const for [ReflectPositive] setter");

    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::Yes,
                                         detail::OnlyPositiveNumbersWithFallback::No,
                                         detail::NoDefaultValue<uint32>>(target, krys::move(name), value);
    }
    else if constexpr (SameType<TValue, double>)
    {
      return detail::ReflectDouble<detail::OnlyPositiveNumbers::Yes>(target, krys::move(name), value);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectPositive] (setter)");
    }
  }

  /// @brief Represents the `[ReflectPositive][ReflectDefault]` combination of IDL
  /// attributes (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectpositive
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  template <ReflectPositiveType TValue, ReflectDefault<TValue> DefaultValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> ReflectPositive(const Target &target,
                                                                      DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<
        detail::OnlyPositiveNumbers::Yes, detail::OnlyPositiveNumbersWithFallback::No,
        detail::MaybeReflectDefault<uint32>(DefaultValue), detail::NoRange<uint32>>(target, name);
    }
    else if constexpr (SameType<TValue, double>)
    {
      return detail::ReflectDouble<detail::OnlyPositiveNumbers::Yes,
                                   detail::MaybeReflectDefault<double>(DefaultValue)>(target, name);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectPositive][ReflectDefault] (getter)");
    }
  }

  /// @brief Represents the `[ReflectPositive][ReflectDefault]` combination of IDL
  /// attributes (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectpositive
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  template <ReflectPositiveType TValue, ReflectDefault<TValue> DefaultValue, ReflectTarget Target>
  KRYS_NODISCARD
  detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::No, detail::OnlyPositiveNumbers::Yes>
    ReflectPositive(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>, "Target cannot be const for [ReflectPositive][ReflectDefault] setter");

    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::Yes,
                                         detail::OnlyPositiveNumbersWithFallback::No,
                                         detail::MaybeReflectDefault<uint32>(DefaultValue)>(
        target, krys::move(name), value);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectPositive][ReflectDefault] (setter)");
    }
  }

#pragma endregion

#pragma region ReflectPositiveWithFallback

  /// @brief Represents the `[ReflectPositiveWithFallback]` IDL attribute (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectpositivewithfallback
  template <ReflectPositiveWithFallbackType TValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> ReflectPositiveWithFallback(const Target &target,
                                                                                  DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::No,
                                         detail::OnlyPositiveNumbersWithFallback::Yes,
                                         detail::NoDefaultValue<uint32>, detail::NoRange<uint32>>(target,
                                                                                                  name);
    }
    else if constexpr (SameType<TValue, double>)
    {
      return detail::ReflectDouble<detail::OnlyPositiveNumbers::Yes, detail::NoDefaultValue<double>>(target,
                                                                                                     name);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectPositiveWithFallback] (getter)");
    }
  }

  /// @brief Represents the `[ReflectPositiveWithFallback]` IDL attribute (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectpositivewithfallback
  template <ReflectPositiveWithFallbackType TValue, ReflectTarget Target>
  KRYS_NODISCARD
  detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::No, detail::OnlyPositiveNumbers::No>
    ReflectPositiveWithFallback(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>, "Target cannot be const for [ReflectPositiveWithFallback] setter");

    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::No,
                                         detail::OnlyPositiveNumbersWithFallback::Yes,
                                         detail::NoDefaultValue<uint32>>(target, krys::move(name), value);
    }
    else if constexpr (SameType<TValue, double>)
    {
      return detail::ReflectDouble<detail::OnlyPositiveNumbers::Yes>(target, name, value);
    }
    else
    {
      static_assert(DependentFalse<TValue>, "Unknown type for [ReflectPositiveWithFallback] (setter)");
    }
  }

  /// @brief Represents the `[ReflectPositiveWithFallback][ReflectDefault]` combination of IDL
  /// attributes (getter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectpositivewithfallback
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  template <ReflectPositiveWithFallbackType TValue, ReflectDefault<TValue> DefaultValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_get_return_t<TValue> ReflectPositiveWithFallback(const Target &target,
                                                                                  DOMStringView name) noexcept
  {
    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<
        detail::OnlyPositiveNumbers::No, detail::OnlyPositiveNumbersWithFallback::Yes,
        detail::MaybeReflectDefault<uint32>(DefaultValue), detail::NoRange<uint32>>(target, name);
    }
    else if constexpr (SameType<TValue, double>)
    {
      return detail::ReflectDouble<detail::OnlyPositiveNumbers::Yes,
                                   detail::MaybeReflectDefault<double>(DefaultValue)>(target, name);
    }
    else
    {
      static_assert(DependentFalse<TValue>,
                    "Unknown type for [ReflectPositiveWithFallback][ReflectDefault] (getter)");
    }
  }

  /// @brief Represents the `[ReflectPositiveWithFallback][ReflectDefault]` combination of IDL
  /// attributes (setter).
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectpositivewithfallback
  /// @see https://html.spec.whatwg.org/multipage/common-dom-interfaces.html#xattr-reflectdefault
  template <ReflectPositiveWithFallbackType TValue, ReflectDefault<TValue> DefaultValue, ReflectTarget Target>
  KRYS_NODISCARD detail::reflect_set_return_t<TValue, detail::OnlyNonNegativeNumbers::No,
                                              detail::OnlyPositiveNumbers(SameType<TValue, double>)>
    ReflectPositiveWithFallback(Target &target, DOMStringAtom name, TValue value) noexcept
  {
    static_assert(!IsConst<Target>,
                  "Target cannot be const for [ReflectPositiveWithFallback][ReflectDefault] setter");

    if constexpr (SameType<TValue, uint32>)
    {
      return detail::ReflectUnsignedLong<detail::OnlyPositiveNumbers::No,
                                         detail::OnlyPositiveNumbersWithFallback::Yes,
                                         detail::MaybeReflectDefault<uint32>(DefaultValue)>(
        target, krys::move(name), value);
    }
    else if constexpr (SameType<TValue, double>)
    {
      // NOTE: The spec says this attribute can be used for 'double' but doesn't actually handle the case
      // for 'OnlyPositiveWithFallback' for 'double' reflected attributes. Here we assume it has the same
      // behavior as 'OnlyPositive' for 'double'.

      return detail::ReflectDouble<detail::OnlyPositiveNumbers::Yes,
                                   detail::MaybeReflectDefault<double>(DefaultValue)>(target, name, value);
    }
    else
    {
      static_assert(DependentFalse<TValue>,
                    "Unknown type for [ReflectPositiveWithFallback][ReflectDefault] (setter)");
    }
  }

#pragma endregion
}
