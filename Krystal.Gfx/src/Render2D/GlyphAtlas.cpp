#include "Krystal.Gfx/Render2D/GlyphAtlas.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Gfx/Render2D/CoverageBlur.hpp"
#include <algorithm>
#include <bit>
#include <cmath>

namespace krys::gfx
{
  size_t GlyphAtlas::KeyHash::operator()(const Key &key) const noexcept
  {
    size_t seed = static_cast<size_t>(key.Face);
    auto mix = [&](uint32 value)
    {
      seed ^= value + 0x9E'37'79'B9u + (seed << 6u) + (seed >> 2u);
    };
    mix(key.Glyph);
    mix(std::bit_cast<uint32>(key.Size));
    mix(key.Subpixel);
    for (const auto value : key.Linear)
    {
      mix(std::bit_cast<uint32>(value));
    }
    for (const auto value : key.Blur)
    {
      mix(std::bit_cast<uint32>(value));
    }
    return seed;
  }

  GlyphAtlas::GlyphAtlas(Device &device, const GlyphAtlasDesc &desc) noexcept
      : _coverage(device, {.Format = TextureFormat::R8Unorm,
                           .PageSize = desc.PageSize,
                           .MaxPages = desc.MaxPages,
                           .DebugName = u8"Render2D.GlyphPage"}),
        _colour(device, {.Format = TextureFormat::RGBA8Unorm,
                         .PageSize = desc.PageSize,
                         .MaxPages = desc.MaxColourPages,
                         .DebugName = u8"Render2D.ColourGlyphPage"})
  {
  }

  Maybe<GlyphLocation> GlyphAtlas::GetGlyph(const text::FontFace &face, text::Glyph glyph, float size,
                                            uint32 subpixel, const AffineTransform &linear,
                                            Array<float, 2> blur) noexcept
  {
    subpixel %= SubpixelPositions;
    blur = detail::ValidBlur(blur);
    const Key key {.Face = face.Id(),
                   .Glyph = glyph,
                   .Size = size,
                   .Subpixel = subpixel,
                   .Linear = LinearPartF(linear),
                   .Blur = blur};
    auto locate = [&](const Entry &entry)
    {
      auto &pages = entry.Colour ? _colour : _coverage;
      if (entry.Page == NoPage)
      {
        return GlyphLocation {.Texture = {}, .Texels = {}, .Bounds = entry.Bounds, .Colour = entry.Colour};
      }
      pages.MarkUsed(entry.Page);
      return GlyphLocation {.Texture = pages.Texture(entry.Page),
                            .Texels = entry.Texels,
                            .Bounds = entry.Bounds,
                            .Colour = entry.Colour};
    };

    if (auto found = _entries.find(key); found != _entries.end())
    {
      ++_stats.Hits;
      return locate(found->second);
    }

    auto bitmap = face.Rasterise(glyph, size, static_cast<float>(subpixel) / SubpixelPositions,
                                 AffineTransform(linear.A(), linear.B(), linear.C(), linear.D(), 0, 0));
    if (!bitmap)
    {
      return {};
    }
    ++_stats.Rasterised;

    // A shadow's glyph is coverage (a colour glyph's alpha), blurred.
    if ((blur[0] > 0.f || blur[1] > 0.f) && !bitmap->Bounds.IsEmpty())
    {
      CoverageMask coverage {.Bounds = bitmap->Bounds, .Coverage = {}};
      if (bitmap->Colour)
      {
        coverage.Coverage.resize(bitmap->Pixels.size() / 4u);
        for (size_t i = 0u; i < coverage.Coverage.size(); ++i)
        {
          coverage.Coverage[i] = bitmap->Pixels[i * 4u + 3u];
        }
      }
      else
      {
        coverage.Coverage = krys::move(bitmap->Pixels);
      }
      auto blurred = detail::BlurCoverage(coverage, blur);
      bitmap->Bounds = blurred.Bounds;
      bitmap->Pixels = krys::move(blurred.Coverage);
      bitmap->Colour = false;
    }

    Entry entry {.Colour = bitmap->Colour, .Page = NoPage, .Texels = {}, .Bounds = bitmap->Bounds};
    if (!bitmap->Bounds.IsEmpty())
    {
      auto &pages = bitmap->Colour ? _colour : _coverage;
      const bool colour = bitmap->Colour;
      const auto slot =
        pages.Allocate(bitmap->Bounds.Width(), bitmap->Bounds.Height(),
                       [&](uint32 page)
                       {
                         std::erase_if(_entries, [&](const auto &item)
                                       { return item.second.Colour == colour && item.second.Page == page; });
                         ++_stats.PageEvictions;
                       });
      if (!slot)
      {
        return {};
      }
      pages.Write(*slot, Span<const byte>(reinterpret_cast<const byte *>(bitmap->Pixels.data()),
                                          bitmap->Pixels.size()));
      entry.Page = slot->Page;
      entry.Texels = slot->Texels;
    }
    _entries.emplace(key, entry);
    return locate(entry);
  }

  std::pair<int32, uint32> GlyphAtlas::SnapPen(float x) noexcept
  {
    const float quarters = std::round(x * static_cast<float>(SubpixelPositions));
    const auto steps = static_cast<int64>(quarters);
    const auto positions = static_cast<int64>(SubpixelPositions);
    // Floor division, so pens left of the origin land in the pixel to their left.
    int64 pixel = steps / positions;
    int64 quarter = steps % positions;
    if (quarter < 0)
    {
      quarter += positions;
      --pixel;
    }
    return {static_cast<int32>(pixel), static_cast<uint32>(quarter)};
  }
}
