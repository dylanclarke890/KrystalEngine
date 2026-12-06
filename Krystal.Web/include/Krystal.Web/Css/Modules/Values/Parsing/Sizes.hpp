#pragma once

#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/Values/Parsing/MetaConsumer.hpp"
#include "Krystal.Web/Css/Values/Aggregates.hpp"

namespace krys::web::css::parse_property
{
  /// @brief Consumes `<T>{1,2}` as a size: a left-out second value (the height) is the first (the width).
  template <typename T>
  KRYS_NODISCARD Maybe<MinimallySerialisingSpaceSeparatedSize<T>>
    ConsumeSizeOfOneOrTwo(TokenRange &tokens, PropertyParserState &state) noexcept
  {
    auto width = MetaConsumer<T>::Consume(tokens, state);
    if (!width)
    {
      return null;
    }
    auto height = MetaConsumer<T>::Consume(tokens, state);
    if (!height)
    {
      return MinimallySerialisingSpaceSeparatedSize<T> {*width, *width};
    }
    return MinimallySerialisingSpaceSeparatedSize<T> {krys::move(*width), krys::move(*height)};
  }
}
