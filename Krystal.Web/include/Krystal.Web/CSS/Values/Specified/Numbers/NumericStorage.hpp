#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Web/CSS/Values/Specified/Numbers/UnevaluatedCalc.hpp"

namespace krys::web::css::specified
{
  /// @brief A number or a calculation, with a tag for what it's of: a unit, and for a value with
  /// alternatives, which one.
  class NumericStorage
  {
  private:
    union Payload
    {
      double Number;
      calc::Value *Calc;
    };

    Payload _payload;
    uint8 _tag;
    bool _isCalc;

  public:
    /// @brief The tag of an empty `Markable`.
    constexpr static uint8 EmptyTag = 255u;

    NumericStorage(uint8 tag, double number) noexcept
        : _payload {.Number = number}, _tag {tag}, _isCalc {false}
    {
    }

    NumericStorage(uint8 tag, calc::Value &calc) noexcept
        : _payload {.Calc = &calc}, _tag {tag}, _isCalc {true}
    {
      UnevaluatedCalcRef(_payload.Calc);
    }

    NumericStorage(const NumericStorage &other) noexcept
        : _payload {other._payload}, _tag {other._tag}, _isCalc {other._isCalc}
    {
      if (_isCalc)
      {
        UnevaluatedCalcRef(_payload.Calc);
      }
    }

    /// @brief Takes @p other's value, and leaves it 0.
    NumericStorage(NumericStorage &&other) noexcept
        : _payload {other._payload}, _tag {other._tag}, _isCalc {other._isCalc}
    {
      other._payload.Number = 0.0;
      other._isCalc = false;
    }

    NumericStorage &operator=(const NumericStorage &other) noexcept
    {
      // Take the new reference first, so self-assignment can't free the value.
      if (other._isCalc)
      {
        UnevaluatedCalcRef(other._payload.Calc);
      }
      Release();
      _payload = other._payload;
      _tag = other._tag;
      _isCalc = other._isCalc;
      return *this;
    }

    NumericStorage &operator=(NumericStorage &&other) noexcept
    {
      if (this != &other)
      {
        Release();
        _payload = other._payload;
        _tag = other._tag;
        _isCalc = other._isCalc;
        other._payload.Number = 0.0;
        other._isCalc = false;
      }
      return *this;
    }

    ~NumericStorage() noexcept
    {
      Release();
    }

    KRYS_NODISCARD uint8 Tag() const noexcept
    {
      return _tag;
    }

    KRYS_NODISCARD bool IsCalc() const noexcept
    {
      return _isCalc;
    }

    /// @brief The number, if this isn't a calculation.
    KRYS_NODISCARD double Number() const noexcept
    {
      return _payload.Number;
    }

    /// @brief The calculation, if this is one.
    KRYS_NODISCARD calc::Value &Calc() const noexcept
    {
      return *_payload.Calc;
    }

    /// @brief The same number or calculation with another tag.
    KRYS_NODISCARD NumericStorage WithTag(uint8 tag) const noexcept
    {
      NumericStorage result {*this};
      result._tag = tag;
      return result;
    }

    KRYS_NODISCARD bool operator==(const NumericStorage &other) const noexcept
    {
      if (_tag != other._tag || _isCalc != other._isCalc)
      {
        return false;
      }
      return _isCalc ? UnevaluatedCalcBase {*_payload.Calc}.Equal(UnevaluatedCalcBase {*other._payload.Calc})
                     : _payload.Number == other._payload.Number;
    }

  private:
    void Release() noexcept
    {
      if (_isCalc)
      {
        UnevaluatedCalcDeref(_payload.Calc);
      }
    }
  };
}
