#include "Krystal.Text/FontFaceCache.hpp"
#include "Krystal.Core/Move.hpp"

namespace krys::text
{
  const FontFace *FontFaceCache::FaceFor(FreeTypeFace &face, const FontFaceOptions &options) noexcept
  {
    for (const auto &entry : _entries)
    {
      if (entry.Face == &face && entry.Options == options)
      {
        return entry.Drawn.get();
      }
    }

    auto created = FontFace::Create(ShareRef(face), options);
    if (!created)
    {
      return nullptr;
    }
    _entries.push_back({&face, options, krys::move(*created)});
    return _entries.back().Drawn.get();
  }
}
