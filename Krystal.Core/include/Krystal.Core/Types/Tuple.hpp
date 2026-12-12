#pragma once

#include <tuple>

namespace krys
{
  template <typename... Ts>
  using Tuple = std::tuple<Ts...>;
}
