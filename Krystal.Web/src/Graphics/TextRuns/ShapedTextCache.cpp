#include "Krystal.Web/Graphics/TextRuns/ShapedTextCache.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphBuffer.hpp"
#include "Krystal.Web/Graphics/TextRuns/GlyphRun.hpp"

#include <utility>

namespace krys::web
{
  size_t ShapedTextCache::Key::Hash() const noexcept
  {
    return CombineFastHashes(Run.Text, From, To, Run.Expansion, Run.XPos, Run.Direction, LetterSpacing,
                             WordSpacing);
  }

  ShapedTextCache::ShapedTextCache() noexcept = default;

  ShapedTextCache::~ShapedTextCache() noexcept = default;

  const ShapedGlyphs &ShapedTextCache::AddRecent(size_t hash, UniquePtr<Entry> entry) noexcept
  {
    size_t count = 0;
    for (const auto &run : entry->Glyphs.Runs)
    {
      count += run->Glyphs().size();
    }
    if (_recentGlyphs && _recentGlyphs + count > MaxGlyphs)
    {
      _older = std::exchange(_recent, {});
      _recentGlyphs = 0;
    }
    _recentGlyphs += count;
    auto &kept = _recent[hash];
    kept = krys::move(entry);
    return kept->Glyphs;
  }

  const ShapedGlyphs *ShapedTextCache::Find(const Key &key) noexcept
  {
    const auto hash = key.Hash();
    if (const auto it = _recent.find(hash); it != _recent.end())
    {
      return it->second->Key == key ? &it->second->Glyphs : nullptr;
    }
    const auto it = _older.find(hash);
    if (it == _older.end() || it->second->Key != key)
    {
      return nullptr;
    }
    auto entry = krys::move(it->second);
    _older.erase(it);
    return &AddRecent(hash, krys::move(entry));
  }

  const ShapedGlyphs &ShapedTextCache::Add(const Key &key, const GlyphBuffer &glyphs) noexcept
  {
    krys_debug_assert(glyphs.IsFlattened());
    auto entry = CreateUnique<Entry>(utf8_string(key.Run.Text), key, ShapedGlyphs {glyphs.InitialAdvance()});
    entry->Key.Run.Text = entry->Text;
    for (uint32 first = 0; first < glyphs.Size();)
    {
      auto end = first + 1;
      while (end < glyphs.Size() && &glyphs.FontAt(end) == &glyphs.FontAt(first))
      {
        ++end;
      }
      entry->Glyphs.Runs.push_back(GlyphRun::Create(glyphs.FontAt(first), glyphs.Glyphs(first, end - first),
                                                    glyphs.Advances(first, end - first)));
      first = end;
    }
    return AddRecent(key.Hash(), krys::move(entry));
  }
}
