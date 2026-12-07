#include "Krystal.Web/Css/Modules/Fonts/Specified/FontOpentypeTag.hpp"

namespace krys::web::css
{
  void Serialiser<specified::FontOpentypeTag>::operator()(StringBuilder &builder,
                                                          const SerialisationContext &,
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
