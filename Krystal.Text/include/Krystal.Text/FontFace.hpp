#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Types/Expected.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/AffineTransform.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Paint/Path.hpp"
#include "Krystal.Text/FreeTypeFace.hpp"

// FreeType's own declaration of a size handle.
using FT_Size = struct FT_SizeRec_ *;

namespace krys::text
{
  /// @brief How far glyphs' outlines are fitted to the pixel grid.
  enum class FontHinting : uint8
  {
    /// @brief Not at all: glyphs keep their exact shapes.
    None,
    /// @brief Vertically only, so stems and baselines are sharp and widths keep their proportions; what
    /// fontconfig asks for by default, so what Linux browsers draw.
    Slight,
    /// @brief Both ways, as the font's own instructions say.
    Full,
  };

  /// @brief A colour replacing an entry of a colour font's palette.
  struct PaletteColour
  {
    uint32 Index {0};
    uint8 R {0};
    uint8 G {0};
    uint8 B {0};
    uint8 A {255};

    KRYS_NODISCARD bool operator==(const PaletteColour &) const noexcept = default;
  };

  /// @brief Styles a face is drawn in that it doesn't have.
  struct SyntheticStyle
  {
    /// @brief How much a synthetic bold thickens glyphs, as a fraction of the em.
    constexpr static float BoldStrength = 1.f / 24.f;
    /// @brief How far a synthetic oblique leans: its rightward shift per unit of height, a quarter (about 14
    /// degrees), as Chrome's.
    constexpr static float ObliqueSlant = 0.25f;

    /// @brief Thickens glyphs, for a bold the face doesn't have.
    bool Bold {false};
    /// @brief Slants glyphs, for an italic the face doesn't have.
    bool Oblique {false};

    KRYS_NODISCARD bool operator==(const SyntheticStyle &) const noexcept = default;
  };

  /// @brief The colours a colour font's glyphs are drawn in: one of its palettes (`CPAL`), with entries
  /// replaced.
  struct FacePalette
  {
    uint32 Index {0};
    /// @brief Colours replacing entries of that palette; later ones win, and entries it doesn't have are
    /// ignored.
    List<PaletteColour> Overrides;

    KRYS_NODISCARD bool operator==(const FacePalette &) const noexcept = default;
  };

  struct FontFaceOptions
  {
    FontHinting Hinting {FontHinting::Slight};
    SyntheticStyle Synthetic;
    FacePalette Palette;

    KRYS_NODISCARD bool operator==(const FontFaceOptions &) const noexcept = default;
  };

  /// @brief A glyph rasterised for drawing.
  struct GlyphBitmap
  {
    /// @brief The pixels it covers, relative to the pixel the pen is in: the pen is at that pixel's top-left
    /// corner plus the subpixel offset; y points down, so the baseline is y = 0.
    RectI Bounds {};
    /// @brief Rows from the top: one byte of coverage per pixel, or four (premultiplied RGBA) for colour
    /// glyphs.
    List<uint8> Pixels;
    bool Colour {false};
  };

  /// @brief A face of a font as it's drawn: a FreeType face with hinting and synthetic styles,
  /// rasterising glyphs with FreeType into 8-bit coverage (or RGBA, for colour glyphs).
  /// @attention Not thread-safe: it sets its own FreeType size on the shared face as it rasterises.
  class FontFace
  {
    KRYS_NON_COPY_MOVABLE(FontFace);

  private:
    Ref<text::FreeTypeFace> _face;
    FontFaceOptions _options;
    uint64 _id;
    FT_Size _size {nullptr};
    /// @brief The pixels per em `_size` is set to, or 0.
    mutable float _sizeInPixels {0.f};

  public:
    KRYS_NODISCARD static Expected<UniquePtr<FontFace>> Create(Ref<text::FreeTypeFace> face,
                                                               const FontFaceOptions &options = {}) noexcept;

    /// @brief Use `Create`.
    FontFace(Ref<text::FreeTypeFace> &&face, FontFaceOptions options, FT_Size size) noexcept;

    ~FontFace() noexcept;

    KRYS_NODISCARD const text::FreeTypeFace &Face() const noexcept
    {
      return *_face;
    }

    KRYS_NODISCARD const FontFaceOptions &Options() const noexcept
    {
      return _options;
    }

    /// @brief Unique among the faces made in this process, so caches can't mistake a new face for an old one.
    KRYS_NODISCARD uint64 Id() const noexcept
    {
      return _id;
    }

    /// @brief The glyph of `codePoint`, or 0 if the face has none.
    KRYS_NODISCARD uint32 GlyphIndex(char32 codePoint) const noexcept;

    /// @brief How far the pen moves after `glyph` at `size` pixels per em, unhinted, as text is laid out.
    KRYS_NODISCARD float Advance(uint32 glyph, float size) const noexcept;

    /// @brief Rasterises `glyph` at `size` pixels per em, with the pen `subpixel` pixels (0 to 1) right of a
    /// pixel's left edge, under `linear` (its translation is ignored). Hinting applies only without a
    /// transform or synthetic oblique, as fitting to the grid only means anything on it. Nothing if FreeType
    /// can't load it.
    KRYS_NODISCARD Maybe<GlyphBitmap> Rasterise(uint32 glyph, float size, float subpixel,
                                                const AffineTransform &linear = {}) const noexcept;

    /// @brief The outline of `glyph` at `size` pixels per em, the pen at the origin, y pointing down, with
    /// the synthetic styles; unhinted. Empty for a glyph without one.
    KRYS_NODISCARD Path GlyphPath(uint32 glyph, float size) const noexcept;

    /// @brief Whether the face has colour glyphs, which come only as bitmaps.
    KRYS_NODISCARD bool HasColour() const noexcept;

  private:
    /// @brief Makes `_size` the face's size, at `size` pixels per em.
    KRYS_NODISCARD bool UseSize(float size) const noexcept;
  };
}
