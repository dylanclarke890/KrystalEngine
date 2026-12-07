#include "Krystal.Web/Css/Modules/Values/Internals/SideValues.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"

namespace krys::web::css
{
  CSSOMString SerialiseSides(const CSSOMString &top, const CSSOMString &right, const CSSOMString &bottom,
                             const CSSOMString &left) noexcept
  {
    // One value gives every side; two give top and bottom, then right and left; three give top, right and
    // left, then bottom. So drop the left side if it's the right side's, then the bottom if it's the top's,
    // then the right if it's the top's.
    const CSSOMString *sides[] {&top, &right, &bottom, &left};
    uint32 count = 4;
    if (left == right)
    {
      count = 3;
      if (bottom == top)
      {
        count = 2;
        if (right == top)
        {
          count = 1;
        }
      }
    }

    StringBuilder builder;
    for (uint32 index = 0; index < count; ++index)
    {
      if (index > 0)
      {
        builder.Append(u8' ');
      }
      builder.Append(*sides[index]);
    }
    return krys::move(builder).ToString();
  }
}
