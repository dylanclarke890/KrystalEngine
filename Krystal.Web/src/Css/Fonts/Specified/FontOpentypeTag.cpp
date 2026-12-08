#include "Krystal.Web/Css/Fonts/Specified/FontOpentypeTag.hpp"

namespace krys::web::css::traits
{
  void Serialise<specified::FontOpentypeTag>::operator()(StringBuilder &builder,
                                                         const specified::FontOpentypeTag &value) noexcept
  {
    builder.Append(u8'"');
    for (auto character : value.Value)
    {
      builder.Append(static_cast<char8>(character));
    }
    builder.Append(u8'"');
  }
}
