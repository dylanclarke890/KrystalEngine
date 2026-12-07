#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/IterationStatus.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/Values/UnitType.hpp"
#include "Krystal.Web/Css/Values/ValueType.hpp"
#include <new>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css::specified::calc
{
  class Value;
}

namespace krys::web::css
{
  class ToLengthConversionData;

  struct ComputedStyleDependencies;
  struct SerialisationContext;

  enum class ValueId : uint16;

  /// @brief The number a value is: one with a unit as written, or a `calc()`.
  struct ValueNumber
  {
    /// @brief The number written; 0 for a `calc()`.
    double Value {0.0};
    /// @brief The unit written, or the canonical unit of what the `calc()` resolves to (`px` for a length);
    /// `UnitType::Unknown` for a `calc()` mixing a percentage with another quantity.
    UnitType Unit {UnitType::Unknown};
    /// @brief The `calc()`, which the value it's from owns, or null.
    const specified::calc::Value *Calc {nullptr};
  };

  /// @brief A CSS value: specified, computed or declared, as parsed from a style sheet or built by code.
  /// @details Values are reference counted and immutable once built. There are no virtual functions: each
  /// class has a `ValueType`, and the operations below switch on it to call the class's own version
  /// (`CustomCSSText`, `Equals`, and the optional `AddDerivedHash`, `CustomVisitChildren`,
  /// `CustomMayDependOnBaseUrl` and `CustomTraverseSubresources`). Destruction dispatches the same way.
  /// @see https://www.w3.org/TR/css-values-4/
  class Value
  {
    KRYS_NON_COPYABLE(Value);

  protected:
    /// @brief Packed state: the class's tag and flags, and room that some classes use for their own
    /// state so that it costs them no space.
    struct Header
    {
      /// @brief The keyword of a `KeywordValue`.
      css::ValueId Keyword {};
      ValueType Type : EnumBitWidth<ValueType>;
      /// @brief The `initial` a declaration block fills in for a longhand that a shorthand left out.
      bool IsImplicitInitialValue : 1 {false};
      /// @brief Whether the value is never destroyed and never counted, so threads can share it without
      /// writing to it.
      bool IsStatic : 1 {false};
    };

  private:
    mutable uint32 _refCount {1u};

  protected:
    Header _header;

  public:
    // Reference counting, for Ref and RefPtr.

    void AddRef() const noexcept
    {
      if (!_header.IsStatic)
      {
        ++_refCount;
      }
    }

    void SubRef() const noexcept
    {
      if (_header.IsStatic)
      {
        return;
      }

      krys_debug_assert(_refCount > 0u);
      if (--_refCount == 0u)
      {
        delete const_cast<Value *>(this);
      }
    }

    KRYS_NODISCARD bool HasOneRef() const noexcept
    {
      return _refCount == 1u;
    }

    KRYS_NODISCARD uint32 GetRefCount() const noexcept
    {
      return _refCount;
    }

    KRYS_NODISCARD bool IsStatic() const noexcept
    {
      return _header.IsStatic;
    }

    // The class and its flags.

    KRYS_NODISCARD ValueType Type() const noexcept
    {
      return _header.Type;
    }

    KRYS_NODISCARD bool IsImplicitInitialValue() const noexcept
    {
      return _header.IsImplicitInitialValue;
    }

    /// @brief Whether this is a `var()` reference, or a longhand waiting for its shorthand's.
    KRYS_NODISCARD bool HasVariableReferences() const noexcept
    {
      return _header.Type == ValueType::VariableReference || _header.Type == ValueType::PendingSubstitution;
    }

    // Serialisation, comparison and hashing.

    /// @see https://www.w3.org/TR/cssom-1/#serialize-a-css-value
    KRYS_NODISCARD CSSOMString CssText(const SerialisationContext &context) const noexcept;

    /// @brief Whether the values are of the same class and equal.
    KRYS_NODISCARD bool Equals(const Value &other) const noexcept;

    KRYS_NODISCARD bool operator==(const Value &other) const noexcept
    {
      return Equals(other);
    }

    /// @brief Adds the value's contents to @p seed, for deduplicating declaration blocks.
    /// @return False if the value's class has no `AddDerivedHash`, so it can't be hashed.
    KRYS_NODISCARD bool AddHash(size_t &seed) const noexcept;

    // What computing the value needs.

    /// @brief The properties and environment the value needs to be computed, such as `font-size` for `em`.
    KRYS_NODISCARD css::ComputedStyleDependencies ComputedStyleDependencies() const noexcept;

    void CollectComputedStyleDependencies(css::ComputedStyleDependencies &dependencies) const noexcept;

    /// @brief Whether @p conversionData has everything the value's dependencies need.
    KRYS_NODISCARD bool
      CanResolveDependenciesWith(const ToLengthConversionData &conversionData) const noexcept;

    /// @brief Whether the value holds a URL that would resolve differently against another base URL.
    KRYS_NODISCARD bool MayDependOnBaseUrl() const noexcept;

    // Walking.

    /// @brief Calls @p func with each value this one is made of, until it returns `Done`.
    KRYS_NODISCARD IterationStatus VisitChildren(const Func<IterationStatus(Value &)> &func) const noexcept;

    /// @brief Calls @p handler with each loaded resource the value uses, until it returns true.
    /// @return True if @p handler did.
    KRYS_NODISCARD bool
      TraverseSubresources(const Func<bool(const CachedResource &)> &handler) const noexcept;

    // What the value is, if it has only one part.

    /// @brief Whether this is only a keyword.
    KRYS_NODISCARD bool IsValueId() const noexcept
    {
      return ValueId() != css::ValueId {};
    }

    /// @brief The keyword this is, if it's only a keyword; otherwise `ValueId::Invalid`.
    KRYS_NODISCARD css::ValueId ValueId() const noexcept
    {
      return _header.Type == ValueType::Typed ? TypedValueKeyword() : _header.Keyword;
    }

    /// @brief The number or `calc()` this is, if it's only that; otherwise null.
    KRYS_NODISCARD Maybe<ValueNumber> Number() const noexcept;

  protected:
    explicit Value(ValueType type) noexcept : _header {.Type = type}
    {
    }

    /// @brief Marks a value that is shared and never destroyed.
    void MakeStatic() noexcept
    {
      _header.IsStatic = true;
    }

    /// @brief Destroys the value as its own class, found from its `ValueType`.
    void operator delete(Value *value, std::destroying_delete_t) noexcept;

  private:
    /// @brief The keyword a `TypedValue` holds, if it holds only a keyword, for `ValueId()`.
    KRYS_NODISCARD css::ValueId TypedValueKeyword() const noexcept;

    /// @brief Calls @p visitor with this value as its own class.
    template <typename Visitor>
    constexpr decltype(auto) VisitDerived(Visitor &&visitor) noexcept;

    template <typename Visitor>
    constexpr decltype(auto) VisitDerived(Visitor &&visitor) const noexcept;
  };
}
