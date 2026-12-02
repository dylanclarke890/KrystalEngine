#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Text/FontFace.hpp"

namespace krys::text
{
  /// @brief Faces as they're drawn: one per FreeType face and options, made on first use and shared by every
  /// size.
  class FontFaceCache
  {
    KRYS_NON_COPYABLE(FontFaceCache);

  private:
    struct Entry
    {
      const FreeTypeFace *Face;
      FontFaceOptions Options;
      UniquePtr<FontFace> Drawn;
    };

    List<Entry> _entries;

  public:
    FontFaceCache() noexcept = default;

    FontFaceCache(FontFaceCache &&) noexcept = default;

    FontFaceCache &operator=(FontFaceCache &&) noexcept = default;

    ~FontFaceCache() noexcept = default;

    /// @brief @p face drawn with @p options; null if it can't be.
    KRYS_NODISCARD const FontFace *FaceFor(FreeTypeFace &face, const FontFaceOptions &options) noexcept;

    KRYS_NODISCARD size_t Size() const noexcept
    {
      return _entries.size();
    }

    void Clear() noexcept
    {
      _entries.clear();
    }
  };
}
