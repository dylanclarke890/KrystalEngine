#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Core/Types/Pair.hpp"

namespace krys::net
{
  /// @see https://mimesniff.spec.whatwg.org/#mime-type
  struct MimeType
  {
    /// @brief In ASCII lowercase.
    /// @see https://mimesniff.spec.whatwg.org/#type
    utf8_string Type;
    /// @brief In ASCII lowercase.
    /// @see https://mimesniff.spec.whatwg.org/#subtype
    utf8_string Subtype;
    /// @brief An ordered map of names, in ASCII lowercase, to values.
    /// @see https://mimesniff.spec.whatwg.org/#parameters
    List<Pair<utf8_string, utf8_string>> Parameters;

    /// @return The MIME type, or none if @p input isn't a valid one.
    /// @see https://mimesniff.spec.whatwg.org/#parse-a-mime-type
    KRYS_NODISCARD static Maybe<MimeType> Parse(utf8_stringview input) noexcept;

    /// @see https://mimesniff.spec.whatwg.org/#mime-type-essence
    KRYS_NODISCARD utf8_string Essence() const noexcept;

    /// @see https://mimesniff.spec.whatwg.org/#serialize-a-mime-type
    KRYS_NODISCARD utf8_string Serialize() const noexcept;

    KRYS_NODISCARD bool operator==(const MimeType &) const noexcept = default;
  };
}
