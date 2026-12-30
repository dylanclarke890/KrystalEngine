#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"

namespace krys::web
{
  class GlyphBuffer;
  class GlyphRun;

  /// @brief The glyphs that some text is drawn with: in runs of one font each, from left to right.
  struct ShapedGlyphs
  {
    /// @brief How far the first is from where the text is drawn.
    SizeF InitialAdvance;

    SmallList<Ref<const GlyphRun>, 1> Runs;
  };

  /// @brief What text that a font cascade has drawn was shaped into, for it to be drawn again: the text that
  /// has been drawn last, up to a number of glyphs.
  class ShapedTextCache
  {
  public:
    /// @brief The part of a run that's drawn, and what the cascades that share their fonts may differ in.
    struct Key
    {
      TextRun Run;
      uint32 From;
      uint32 To;
      float LetterSpacing;
      float WordSpacing;

      KRYS_NODISCARD bool operator==(const Key &) const noexcept = default;

      KRYS_NODISCARD size_t Hash() const noexcept;
    };

    /// @brief How many glyphs are kept before those that haven't been drawn since as many others are
    /// forgotten.
    constexpr static size_t MaxGlyphs = 4'096;

  private:
    struct Entry
    {
      /// @brief What the key's run is of.
      utf8_string Text;
      ShapedTextCache::Key Key;
      ShapedGlyphs Glyphs;
    };

    /// @brief By their keys' hashes: of two with the same, the last is kept.
    using Entries = HashMap<size_t, UniquePtr<Entry>>;

    Entries _recent;
    /// @brief Those that were drawn before the recent ones, and haven't been since.
    Entries _older;
    size_t _recentGlyphs {0};

  public:
    ShapedTextCache() noexcept;

    ~ShapedTextCache() noexcept;

    /// @brief What @p key was shaped into, or null if it's not known. It lasts until the next call.
    KRYS_NODISCARD const ShapedGlyphs *Find(const Key &key) noexcept;

    /// @brief Keeps @p glyphs, which are flattened, as what @p key is shaped into.
    /// @return Those, until the next call.
    const ShapedGlyphs &Add(const Key &key, const GlyphBuffer &glyphs) noexcept;

  private:
    const ShapedGlyphs &AddRecent(size_t hash, UniquePtr<Entry> entry) noexcept;
  };
}
