#pragma once

#include "Krystal.Core/Containers/EnumSet.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Maybe.hpp"

namespace krys::web::css
{
  /// @brief The pseudo-elements that have their own style (those not backed by an element).
  enum class PseudoElementType : uint8
  {
    FirstLine,
    FirstLetter,
    GrammarError,
    Highlight,
    Marker,
    Before,
    After,
    Selection,
    Backdrop,
    SpellingError,
    TargetText,
    Checkmark,
    PickerIcon,
  };

  consteval PseudoElementType MaxEnumValue(PseudoElementType) noexcept
  {
    return PseudoElementType::PickerIcon;
  }

  /// @brief The pseudo-elements a style can be resolved for.
  constexpr EnumSet<PseudoElementType> AllPublicPseudoElementTypes {
    PseudoElementType::FirstLine,     PseudoElementType::FirstLetter, PseudoElementType::GrammarError,
    PseudoElementType::Highlight,     PseudoElementType::Marker,      PseudoElementType::Before,
    PseudoElementType::After,         PseudoElementType::Selection,   PseudoElementType::Backdrop,
    PseudoElementType::SpellingError, PseudoElementType::TargetText,  PseudoElementType::Checkmark,
    PseudoElementType::PickerIcon,
  };

  /// @brief The pseudo-element whose style @p type's inherits from, rather than its element's: `::first-line`
  /// for `::first-letter`.
  KRYS_NODISCARD constexpr Maybe<PseudoElementType> ParentPseudoElement(PseudoElementType type) noexcept
  {
    return type == PseudoElementType::FirstLetter ? Maybe {PseudoElementType::FirstLine} : null;
  }
}
