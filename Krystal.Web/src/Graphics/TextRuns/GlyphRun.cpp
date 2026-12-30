#include "Krystal.Web/Graphics/TextRuns/GlyphRun.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"

namespace krys::web
{
  GlyphRun::GlyphRun(const web::Font &font, Span<const text::Glyph> glyphs,
                     Span<const SizeF> advances) noexcept
      : _font(ShareRef(font)), _glyphs(glyphs.begin(), glyphs.end()),
        _advances(advances.begin(), advances.end())
  {
  }

  GlyphRun::~GlyphRun() noexcept = default;

  Ref<const GlyphRun> GlyphRun::Create(const web::Font &font, Span<const text::Glyph> glyphs,
                                       Span<const SizeF> advances) noexcept
  {
    return AdoptRef(*new GlyphRun(font, glyphs, advances));
  }

  const RectF &GlyphRun::InkBounds() const noexcept
  {
    if (!_inkBounds)
    {
      auto bounds = RectF {};
      auto pen = PointF {};
      for (size_t index = 0; index < _glyphs.size(); ++index)
      {
        auto ink = _font->BoundsForGlyph(_glyphs[index]);
        ink.MoveBy(pen);
        bounds.Unite(ink);
        if (index < _advances.size())
        {
          pen += _advances[index];
        }
      }
      _inkBounds = bounds;
    }
    return *_inkBounds;
  }
}
