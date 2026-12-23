#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Numeric.hpp"
#include "Krystal.Core/Strings/String.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Maths/Geometry/Rect.hpp"
#include "Krystal.Text/Glyph.hpp"
#include "Krystal.Text/HarfBuzz.hpp"

// FreeType's own declarations of these handles.
using FT_Face = struct FT_FaceRec_ *;

namespace krys
{
  class Path;
}

namespace krys::text
{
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

  /// @brief Whether glyphs are laid out across or down.
  enum class GlyphOrientation : uint8
  {
    Horizontal,
    Vertical,
  };

  consteval GlyphOrientation MaxEnumValue(GlyphOrientation) noexcept
  {
    return GlyphOrientation::Vertical;
  }

  /// @brief A face's vertical metrics and underline, in font units.
  struct FaceMetrics
  {
    /// @brief How far the face reaches above the baseline: the OS/2 table's typographic ascender when it says
    /// to use those, otherwise the face's.
    float Ascent {0};
    /// @brief How far it reaches below the baseline, as a positive distance.
    float Descent {0};
    float LineGap {0};
    /// @brief From the OS/2 table, when it has them.
    Maybe<float> CapHeight;
    Maybe<float> XHeight;
    /// @brief The underline's top, above the baseline (so negative below it), and its thickness.
    float UnderlinePosition {0};
    float UnderlineThickness {0};
  };

  /// @brief The style a face says it has.
  struct FaceStyle
  {
    /// @brief From 1 to 1,000: the OS/2 weight class, or 700 or 400 from the face's bold flag.
    float Weight {400.f};
    /// @brief As a percentage of the normal width, from the OS/2 width class.
    float Width {100.f};
    /// @brief Whether the face is italic or oblique.
    bool Italic {false};

    constexpr bool operator==(const FaceStyle &) const noexcept = default;
  };

  /// @brief An axis of a variable font.
  struct FontVariationAxis
  {
    /// @brief The axis's OpenType tag, as a big-endian integer.
    uint32 Tag {0};
    float Minimum {0};
    float Default {0};
    float Maximum {0};
  };

  /// @brief A value for an axis of a variable font.
  struct FontVariationValue
  {
    /// @brief The axis's OpenType tag, as a big-endian integer.
    uint32 Tag {0};
    float Value {0};

    constexpr bool operator==(const FontVariationValue &) const noexcept = default;
  };

  /// @brief The contents of a font file (a font or a collection of fonts), which FreeType reads in place.
  class FontFileData final : public RefCounted<FontFileData>
  {
    KRYS_NON_COPY_MOVABLE(FontFileData);

  private:
    List<byte> _owned;
    Span<const byte> _bytes;

    FontFileData(List<byte> &&owned) noexcept;

    explicit FontFileData(Span<const byte> external) noexcept;

  public:
    /// @brief Font data that the object owns.
    KRYS_NODISCARD static Ref<FontFileData> Create(List<byte> &&bytes) noexcept;

    /// @brief Font data that lives as long as the program (such as a bundled font).
    KRYS_NODISCARD static Ref<FontFileData> CreateStatic(Span<const byte> bytes) noexcept;

    KRYS_NODISCARD Span<const byte> Bytes() const noexcept
    {
      return _bytes;
    }
  };

  /// @brief One face of a font file, opened with FreeType: its names, its style and the FreeType face that
  /// metrics and glyphs are read from. The face has no size set: its users measure in font units, or make
  /// FreeType sizes of their own, so none changes what another reads.
  class FreeTypeFace final : public RefCounted<FreeTypeFace>
  {
    KRYS_NON_COPY_MOVABLE(FreeTypeFace);

  private:
    Ref<FontFileData> _data;
    FT_Face _face {nullptr};
    utf8_string _familyName;
    utf8_string _styleName;
    utf8_string _postScriptName;
    FaceStyle _style;
    bool _isFixedPitch {false};
    List<FontVariationAxis> _variationAxes;
    List<FontVariationValue> _variations;
    List<Ref<FreeTypeFace>> _instances;
    mutable HbUniquePtr<hb_face_t> _harfBuzzFace;

    FreeTypeFace(Ref<FontFileData> &&data, FT_Face face) noexcept;

  public:
    ~FreeTypeFace() noexcept;

    /// @brief Opens face @p faceIndex of @p data, or null if FreeType can't read it as a scalable font.
    KRYS_NODISCARD static RefPtr<FreeTypeFace> Create(Ref<FontFileData> data, uint32 faceIndex) noexcept;

    /// @brief The number of faces in @p data (more than one for a font collection), or 0 if FreeType can't
    /// read it.
    KRYS_NODISCARD static uint32 FaceCount(const FontFileData &data) noexcept;

    KRYS_NODISCARD FT_Face Face() const noexcept
    {
      return _face;
    }

    /// @brief The family name, as FreeType reports it.
    KRYS_NODISCARD const utf8_string &FamilyName() const noexcept
    {
      return _familyName;
    }

    KRYS_NODISCARD const utf8_string &StyleName() const noexcept
    {
      return _styleName;
    }

    KRYS_NODISCARD const utf8_string &PostScriptName() const noexcept
    {
      return _postScriptName;
    }

    KRYS_NODISCARD const FaceStyle &Style() const noexcept
    {
      return _style;
    }

    KRYS_NODISCARD bool IsFixedPitch() const noexcept
    {
      return _isFixedPitch;
    }

    /// @brief Whether the face has colour glyphs (an emoji font, say), which come only as bitmaps.
    KRYS_NODISCARD bool HasColour() const noexcept;

    /// @brief The axes of a variable font: none for any other.
    KRYS_NODISCARD const List<FontVariationAxis> &VariationAxes() const noexcept
    {
      return _variationAxes;
    }

    KRYS_NODISCARD bool HasVariationAxis(uint32 tag) const noexcept;

    /// @brief The axes this instance of a variable font isn't at the default of.
    KRYS_NODISCARD const List<FontVariationValue> &Variations() const noexcept
    {
      return _variations;
    }

    /// @brief This face at @p values: a later value for an axis beats an earlier one, values are clamped to
    /// the axis, and those for axes it doesn't have are ignored. The instance is a face of its own, kept for
    /// the next time, or this face itself if that changes nothing.
    KRYS_NODISCARD Ref<FreeTypeFace> WithVariations(Span<const FontVariationValue> values) noexcept;

    /// @brief Gives @p font this instance's axis values.
    void ApplyVariations(hb_font_t *font) const noexcept;

    /// @brief The HarfBuzz face of this face, read from the same font data.
    KRYS_NODISCARD hb_face_t *HarfBuzzFace() const noexcept;

    KRYS_NODISCARD uint32 UnitsPerEm() const noexcept;

    /// @brief The glyph of @p codePoint, or 0 if the face has none.
    KRYS_NODISCARD Glyph GlyphIndex(char32 codePoint) const noexcept;

    /// @brief The glyph of @p codePoint followed by the variation selector @p variation, or 0.
    KRYS_NODISCARD Glyph GlyphIndex(char32 codePoint, char32 variation) const noexcept;

    /// @brief The contents of the OpenType table @p tag, or null if the face doesn't have it.
    KRYS_NODISCARD Maybe<List<byte>> OpenTypeTable(uint32 tag) const noexcept;

    KRYS_NODISCARD FaceMetrics Metrics() const noexcept;

    /// @brief The ink bounds of @p glyph in @p synthetic, from its origin on the baseline, in font units with
    /// y pointing up (the rect's y is its top), unhinted; null if FreeType can't load it.
    KRYS_NODISCARD Maybe<RectF> GlyphBounds(Glyph glyph, const SyntheticStyle &synthetic = {}) const noexcept;

    /// @brief Where the pen is as @p glyph is drawn upright on a line running down, from its origin on the
    /// baseline, in font units with y pointing up: above its top, across from its middle. Null if FreeType
    /// can't load it.
    KRYS_NODISCARD Maybe<PointF> VerticalOrigin(Glyph glyph) const noexcept;

    /// @brief How far the pen moves after @p glyph along @p orientation, in font units; null if FreeType
    /// can't tell.
    KRYS_NODISCARD Maybe<float> GlyphAdvance(Glyph glyph, GlyphOrientation orientation) const noexcept;

    /// @brief The outline of @p glyph at @p size pixels per em in @p synthetic, the pen at the origin and y
    /// pointing down; unhinted. Empty for a glyph without one.
    KRYS_NODISCARD Path GlyphOutline(Glyph glyph, float size, const SyntheticStyle &synthetic) const noexcept;
  };
}
