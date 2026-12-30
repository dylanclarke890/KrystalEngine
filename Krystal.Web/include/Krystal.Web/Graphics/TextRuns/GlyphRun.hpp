#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Maths/Geometry/Size.hpp"
#include "Krystal.Text/Glyph.hpp"

namespace krys::web
{
  class Font;

  /// @brief Glyphs of one font that are drawn together, each past those before it by their advances. What
  /// keeps shaped text and what records it being drawn share it.
  /// @note Not usable from multiple threads, as its font isn't.
  class GlyphRun : public RefCounted<GlyphRun>
  {
    KRYS_NON_COPY_MOVABLE(GlyphRun);

  private:
    Ref<const web::Font> _font;
    List<text::Glyph> _glyphs;
    List<SizeF> _advances;
    /// @brief Found when it's first asked for.
    mutable Maybe<RectF> _inkBounds;

    GlyphRun(const web::Font &font, Span<const text::Glyph> glyphs, Span<const SizeF> advances) noexcept;

  public:
    ~GlyphRun() noexcept;

    KRYS_NODISCARD static Ref<const GlyphRun> Create(const web::Font &font, Span<const text::Glyph> glyphs,
                                                     Span<const SizeF> advances) noexcept;

    KRYS_NODISCARD const Ref<const web::Font> &GetFont() const noexcept
    {
      return _font;
    }

    KRYS_NODISCARD const List<text::Glyph> &Glyphs() const noexcept
    {
      return _glyphs;
    }

    KRYS_NODISCARD const List<SizeF> &Advances() const noexcept
    {
      return _advances;
    }

    /// @brief A rectangle around the glyphs' ink, from where the first is drawn, on a line that runs across.
    KRYS_NODISCARD const RectF &InkBounds() const noexcept;
  };
}
