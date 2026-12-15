#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include <concepts> // NOLINT(portability-restrict-system-includes): the engine wrapper itself
#include <utility>
#include <xutility>

namespace krys::detail_concepts
{
  template <typename T, template <typename...> class Templ>
  struct IsSpecializationOf : std::false_type
  {
  };

  template <typename... T, template <typename...> class Templ>
  struct IsSpecializationOf<Templ<T...>, Templ> : std::true_type
  {
  };

  /// @brief The specialization of @p Templ that a value is, or derives from.
  template <template <typename...> class Templ>
  struct SpecializationBaseOf
  {
    template <typename... T>
    KRYS_NODISCARD constexpr const Templ<T...> &operator()(const Templ<T...> &value) const noexcept
    {
      return value;
    }
  };
}

namespace krys
{
  template <typename T>
  concept Integral = std::is_integral_v<T>;

  template <typename T>
  concept Unsigned = std::is_unsigned_v<T>;

  template <typename T>
  concept Signed = std::is_signed_v<T>;

  template <typename T>
  concept SignedIntegral = Integral<T> && Signed<T>;

  template <typename T>
  concept UnsignedIntegral = Integral<T> && Unsigned<T>;

  template <typename T>
  concept FloatingPoint = std::is_floating_point_v<T>;

  template <typename T>
  concept Number = Integral<T> || FloatingPoint<T>;

  template <typename T>
  concept Scalar = std::is_scalar_v<T>;

  template <typename T>
  concept Void = std::is_void_v<T>;

  template <typename T>
  concept IsPointer = std::is_pointer_v<T>;

  template <typename T>
  concept IsMemberObjectPointer = std::is_member_object_pointer_v<T>;

  template <typename T>
  concept IsMemberPointer = std::is_member_pointer_v<T>;

  template <typename T>
  concept IsEnum = std::is_enum_v<T>;

  template <typename T>
  concept IsArray = std::is_array_v<T>;

  template <typename T>
  concept IsFunction = std::is_function_v<T>;

  template <typename TFunc, typename... Args>
  concept Callable = std::invocable<TFunc, Args...>;

  template <typename TFunc, typename... Args>
  concept NoThrowInvocable = std::is_nothrow_invocable_v<TFunc, Args...>;

  template <typename TReturn, typename TFunc, typename... Args>
  concept InvocableReturns = std::is_invocable_r_v<TReturn, TFunc, Args...>;

  template <typename TReturn, typename TFunc, typename... Args>
  concept NoThrowInvocableReturns = std::is_nothrow_invocable_r_v<TReturn, TFunc, Args...>;

  /// @brief Checks type `T` is callable type that does not cause side effects.
  template <typename T, typename... Args>
  concept RegularCallable = std::regular_invocable<T, Args...>;

  template <typename T, typename... Args>
  concept Predicate = std::predicate<T, Args...>;

  template <typename T, typename... Args>
  concept Constructible = std::is_constructible_v<T, Args...>;

  template <typename T, typename... Args>
  concept TriviallyConstructible = std::is_trivially_constructible_v<T, Args...>;

  template <typename T, typename... Args>
  concept NoThrowConstructible = std::is_nothrow_constructible_v<T, Args...>;

  template <typename T>
  concept DefaultConstructible = std::is_default_constructible_v<T>;

  template <typename T>
  concept TriviallyDefaultConstructible = std::is_trivially_default_constructible_v<T>;

  template <typename T>
  concept NoThrowDefaultConstructible = std::is_nothrow_default_constructible_v<T>;

  template <typename TTo, typename TFrom>
  concept Assignable = std::is_assignable_v<TTo, TFrom>;

  template <typename TTo, typename TFrom>
  concept TriviallyAssignable = std::is_trivially_assignable_v<TTo, TFrom>;

  template <typename TTo, typename TFrom>
  concept NoThrowAssignable = std::is_nothrow_assignable_v<TTo, TFrom>;

  template <typename T>
  concept Destructible = std::is_destructible_v<T>;

  template <typename T>
  concept TriviallyDestructible = std::is_trivially_destructible_v<T>;

  template <typename T>
  concept NoThrowDestructible = std::is_nothrow_destructible_v<T>;

  template <typename T>
  concept CopyConstructible = std::is_copy_constructible_v<T>;

  template <typename T>
  concept TriviallyCopyConstructible = std::is_trivially_copy_constructible_v<T>;

  template <typename T>
  concept NoThrowCopyConstructible = std::is_nothrow_copy_constructible_v<T>;

  template <typename T>
  concept CopyAssignable = std::is_copy_assignable_v<T>;

  template <typename T>
  concept TriviallyCopyAssignable = std::is_trivially_copy_assignable_v<T>;

  template <typename T>
  concept NoThrowCopyAssignable = std::is_nothrow_copy_assignable_v<T>;

  template <typename T>
  concept TriviallyCopyable = std::is_trivially_copyable_v<T>;

  template <typename T>
  concept MoveConstructible = std::is_move_constructible_v<T>;

  template <typename T>
  concept TriviallyMoveConstructible = std::is_trivially_move_constructible_v<T>;

  template <typename T>
  concept NoThrowMoveConstructible = std::is_nothrow_move_constructible_v<T>;

  template <typename T>
  concept MoveAssignable = std::is_move_assignable_v<T>;

  template <typename T>
  concept TriviallyMoveAssignable = std::is_trivially_move_assignable_v<T>;

  template <typename T>
  concept NoThrowMoveAssignable = std::is_nothrow_move_assignable_v<T>;

  template <typename T>
  concept TriviallyMovable = TriviallyMoveAssignable<T> && TriviallyMoveConstructible<T>;

  template <typename T, typename... Args>
  concept ConstructibleFrom = std::constructible_from<T, Args...>;

  template <typename TDerived, typename TBase>
  concept DerivedFrom = std::derived_from<TDerived, TBase>;

  template <typename TBase, typename TDerived>
  concept BaseOf = std::is_base_of_v<TBase, TDerived>;

  template <typename T, typename U>
  concept SameType = std::is_same_v<T, U>;

  template <typename T, typename... Types>
  concept SameAsAnyOf = std::disjunction_v<std::is_same<T, Types>...>;

  template <typename T>
  concept Reference = std::is_reference_v<T>;

  /// @brief Determines whether the given type is an l-value reference.
  template <typename T>
  concept LValueRef = std::is_lvalue_reference<T>::value;

  /// @brief Determines whether the given type is an r-value reference.
  template <typename T>
  concept RValueRef = std::is_rvalue_reference<T>::value;

  template <typename T>
  concept IsConst = std::is_const_v<remove_ref_t<T>>;

  template <typename T>
  concept Class = std::is_class_v<T>;

  template <typename T>
  concept IsFinal = std::is_final_v<T>;

  /// @brief Concept that checks whether TFrom is convertible to TTo.
  template <typename TFrom, typename TTo>
  concept ConvertibleTo = std::convertible_to<TFrom, TTo>;

  template <typename TFrom, typename TTo>
  concept NoThrowConvertibleTo = std::is_nothrow_convertible_v<TFrom, TTo>;

  template <typename T>
  concept EqualityComparable = requires(T a, T b) {
    { a == b } -> SameType<bool>;
  };

  template <typename T>
  concept InEqualityComparable = requires(T a, T b) {
    { a != b } -> SameType<bool>;
  };

  template <typename T>
  concept LessThanComparable = requires(T a, T b) {
    { a < b } -> SameType<bool>;
  };

  template <typename T>
  concept GreaterThanComparable = requires(T a, T b) {
    { a > b } -> SameType<bool>;
  };

  template <typename T>
  concept HasStandardLayout = std::is_standard_layout_v<T>;

  /// @brief Checks whether the given full, complete type from the first argument is related to the raw
  /// template name provided in the second.
  template <typename T, template <typename...> class Templ>
  concept IsSpecializationOf = ::krys::detail_concepts::IsSpecializationOf<remove_cvref_t<T>, Templ>::value;

  /// @brief Whether @p T is, or derives from, a type that @p TBaseOf accepts. @p TBaseOf is a function object
  /// with an overload for each specialization of a template, taking it by const reference and returning it:
  /// calling it finds the specialization a derived type is, as overload resolution converts to a base. It
  /// stands in for a template template parameter, which can't take a template with non-type or constrained
  /// parameters.
  ///
  /// struct FunctionBaseOf
  /// {
  ///   template <typename TName, typename T>
  ///   constexpr const Function<TName, T> &operator()(const Function<TName, T> &value) const noexcept
  ///   {
  ///     return value;
  ///   }
  /// };
  template <typename T, typename TBaseOf>
  concept HasDeducibleBase = requires(const T &value) { TBaseOf {}(value); };

  /// @brief The type that @p T is, or derives from, that @p TBaseOf accepts.
  template <typename T, typename TBaseOf>
  requires HasDeducibleBase<T, TBaseOf>
  using DeducedBase = remove_cvref_t<decltype(TBaseOf {}(std::declval<const T &>()))>;

  /// @brief Whether @p T is a specialization of @p Templ, or a class derived from one.
  template <typename T, template <typename...> class Templ>
  concept DerivedFromSpecializationOf =
    HasDeducibleBase<T, ::krys::detail_concepts::SpecializationBaseOf<Templ>>;

  /// @brief The specialization of @p Templ that @p T is, or derives from.
  template <typename T, template <typename...> class Templ>
  using SpecializationBase = DeducedBase<T, ::krys::detail_concepts::SpecializationBaseOf<Templ>>;

  template <typename TFrom, typename TTo>
  concept NonDerivedCompatiblePointer = ConvertibleTo<TFrom (*)[], TTo (*)[]>;

  template <typename T>
  concept HasUniqueObjectRepresentations = std::has_unique_object_representations_v<T>;

  template <typename T>
  concept IsEmpty = std::is_empty_v<T>;

  template <typename T>
  concept Swappable = std::is_swappable_v<T>;

  template <typename T>
  concept NoThrowSwappable = std::is_nothrow_swappable_v<T>;

  template <typename T>
  concept ToAddressable = requires(T &&t) {
    { std::to_address(std::forward<T>(t)) };
  };

  /// @brief Detects whether a type is complete. Based on 'Detecting in C++ whether a type is defined, part 3:
  /// SFINAE and incomplete types'
  /// @see <https://devblogs.microsoft.com/oldnewthing/20190710-00/?p=102678>
  template <typename, typename = void>
  constexpr bool IsTypeComplete = false;

  template <typename T>
  constexpr bool IsTypeComplete<T, void_t<decltype(sizeof(T))>> = true;

  template <bool... Bs>
  constexpr bool AllTrue =
    SameType<std::integer_sequence<bool, true, Bs...>, std::integer_sequence<bool, Bs..., true>>;

  template <typename T>
  concept IsChar = SameAsAnyOf<T, char, schar, uchar, char8, char16, char32, wchar>;

  template <typename T>
  concept IsCharOrByte = IsChar<T> || SameType<T, byte>;

  template <typename T>
  concept SupportsCheckedPtr = requires(T &value) {
    { value.AddRefChecked() } -> SameType<void>;
    { value.SubRefChecked() } -> SameType<void>;
    { value.GetRefCountChecked() } -> ConvertibleTo<uint32>;
  };

  template <typename T>
  concept SupportsRefPtr = requires(T &value) {
    { value.AddRef() } -> SameType<void>;
    { value.SubRef() } -> SameType<void>;
    { value.GetRefCount() } -> ConvertibleTo<uint32>;
  };
}
