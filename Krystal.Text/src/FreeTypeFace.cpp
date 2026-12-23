#include "Krystal.Text/FreeTypeFace.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Paint/Path.hpp"
#include <algorithm>
#include <cmath>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MULTIPLE_MASTERS_H
#include FT_ADVANCES_H
#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H

namespace krys::text
{
  /// @brief The FreeType library every face is opened with. It's never closed.
  KRYS_NODISCARD static FT_Library Library() noexcept
  {
    static FT_Library library = []
    {
      FT_Library result = nullptr;
      [[maybe_unused]] auto error = FT_Init_FreeType(&result);
      krys_assert_msg(!error, "FreeType couldn't be initialised");
      return result;
    }();
    return library;
  }

  // MARK: - FontFileData

  FontFileData::FontFileData(List<byte> &&owned) noexcept : _owned(krys::move(owned)), _bytes(_owned)
  {
  }

  FontFileData::FontFileData(Span<const byte> external) noexcept : _bytes(external)
  {
  }

  Ref<FontFileData> FontFileData::Create(List<byte> &&bytes) noexcept
  {
    return AdoptRef(*new FontFileData(krys::move(bytes)));
  }

  Ref<FontFileData> FontFileData::CreateStatic(Span<const byte> bytes) noexcept
  {
    return AdoptRef(*new FontFileData(bytes));
  }

  // MARK: - FreeTypeFace

  KRYS_NODISCARD static FT_Face OpenFace(const FontFileData &data, FT_Long faceIndex) noexcept
  {
    auto bytes = data.Bytes();
    FT_Face face = nullptr;
    if (FT_New_Memory_Face(Library(), reinterpret_cast<const FT_Byte *>(bytes.data()),
                           static_cast<FT_Long>(bytes.size()), faceIndex, &face))
    {
      return nullptr;
    }
    return face;
  }

  /// @brief The font-stretch percentage of an OS/2 width class.
  /// @see https://learn.microsoft.com/typography/opentype/spec/os2#uswidthclass
  KRYS_NODISCARD static float WidthForWidthClass(FT_UShort widthClass) noexcept
  {
    switch (widthClass)
    {
      case 1:  return 50;
      case 2:  return 62.5f;
      case 3:  return 75;
      case 4:  return 87.5f;
      case 6:  return 112.5f;
      case 7:  return 125;
      case 8:  return 150;
      case 9:  return 200;
      default: return 100;
    }
  }

  KRYS_NODISCARD static FaceStyle StyleOfFace(FT_Face face) noexcept
  {
    constexpr FT_UShort italicMask = 1 << 0;
    constexpr FT_UShort obliqueMask = 1 << 9;

    FaceStyle style {.Weight = face->style_flags & FT_STYLE_FLAG_BOLD ? 700.f : 400.f,
                     .Width = 100.f,
                     .Italic = (face->style_flags & FT_STYLE_FLAG_ITALIC) != 0};
    if (auto *os2 = static_cast<TT_OS2 *>(FT_Get_Sfnt_Table(face, FT_SFNT_OS2));
        os2 && os2->version != 0xFFFF)
    {
      if (os2->usWeightClass)
      {
        style.Weight = static_cast<float>(std::clamp<FT_UShort>(os2->usWeightClass, 1, 1'000));
      }
      style.Width = WidthForWidthClass(os2->usWidthClass);
      style.Italic = style.Italic || (os2->fsSelection & (italicMask | obliqueMask));
    }
    return style;
  }

  KRYS_NODISCARD static utf8_string ToString(const char *name) noexcept
  {
    if (!name)
    {
      return {};
    }
    return utf8_string {reinterpret_cast<const char8 *>(name)};
  }

  KRYS_NODISCARD static List<FontVariationAxis> VariationAxesOfFace(FT_Face face) noexcept
  {
    List<FontVariationAxis> axes;
    FT_MM_Var *variations = nullptr;
    if (!FT_HAS_MULTIPLE_MASTERS(face) || FT_Get_MM_Var(face, &variations))
    {
      return axes;
    }
    constexpr float fixedOne = 65'536.f;
    for (FT_UInt i = 0; i < variations->num_axis; ++i)
    {
      const auto &axis = variations->axis[i];
      axes.push_back({static_cast<uint32>(axis.tag), static_cast<float>(axis.minimum) / fixedOne,
                      static_cast<float>(axis.def) / fixedOne, static_cast<float>(axis.maximum) / fixedOne});
    }
    FT_Done_MM_Var(Library(), variations);
    return axes;
  }

  FreeTypeFace::FreeTypeFace(Ref<FontFileData> &&data, FT_Face face) noexcept
      : _data(krys::move(data)), _face(face), _familyName(ToString(face->family_name)),
        _styleName(ToString(face->style_name)), _postScriptName(ToString(FT_Get_Postscript_Name(face))),
        _style(StyleOfFace(face)), _isFixedPitch(FT_IS_FIXED_WIDTH(face)),
        _variationAxes(VariationAxesOfFace(face))
  {
  }

  FreeTypeFace::~FreeTypeFace() noexcept
  {
    FT_Done_Face(_face);
  }

  RefPtr<FreeTypeFace> FreeTypeFace::Create(Ref<FontFileData> data, uint32 faceIndex) noexcept
  {
    auto *face = OpenFace(*data, static_cast<FT_Long>(faceIndex));
    if (!face)
    {
      return nullptr;
    }
    // Only scalable fonts can be laid out at any size.
    if (!FT_IS_SCALABLE(face) || !face->units_per_EM)
    {
      FT_Done_Face(face);
      return nullptr;
    }
    // Glyphs are looked up by Unicode code point.
    if (FT_Select_Charmap(face, FT_ENCODING_UNICODE))
    {
      FT_Done_Face(face);
      return nullptr;
    }
    return AdoptRef(*new FreeTypeFace(krys::move(data), face));
  }

  uint32 FreeTypeFace::FaceCount(const FontFileData &data) noexcept
  {
    // Face index -1 only reads the number of faces.
    auto *face = OpenFace(data, -1);
    if (!face)
    {
      return 0;
    }
    auto count = static_cast<uint32>(face->num_faces);
    FT_Done_Face(face);
    return count;
  }

  bool FreeTypeFace::HasVariationAxis(uint32 tag) const noexcept
  {
    return std::ranges::any_of(_variationAxes,
                               [&](const FontVariationAxis &axis) { return axis.Tag == tag; });
  }

  Ref<FreeTypeFace> FreeTypeFace::WithVariations(Span<const FontVariationValue> values) noexcept
  {
    // The axes in the font's order, and those away from their defaults.
    List<FT_Fixed> coordinates;
    List<FontVariationValue> variations;
    for (const auto &axis : _variationAxes)
    {
      float value = axis.Default;
      for (const auto &candidate : values)
      {
        if (candidate.Tag == axis.Tag)
        {
          value = std::clamp(candidate.Value, axis.Minimum, axis.Maximum);
        }
      }
      coordinates.push_back(static_cast<FT_Fixed>(std::lround(static_cast<double>(value) * 65'536.0)));
      if (value != axis.Default)
      {
        variations.push_back({axis.Tag, value});
      }
    }
    if (variations == _variations)
    {
      return ShareRef(*this);
    }

    for (auto &instance : _instances)
    {
      if (instance->_variations == variations)
      {
        return instance;
      }
    }

    // Variations are the state of a FreeType face, so an instance needs one of its own.
    auto *face = OpenFace(*_data, _face->face_index);
    if (!face)
    {
      return ShareRef(*this);
    }
    if (FT_Select_Charmap(face, FT_ENCODING_UNICODE)
        || FT_Set_Var_Design_Coordinates(face, static_cast<FT_UInt>(coordinates.size()), coordinates.data()))
    {
      FT_Done_Face(face);
      return ShareRef(*this);
    }
    Ref<FreeTypeFace> instance = AdoptRef(*new FreeTypeFace(Ref<FontFileData>(_data), face));
    instance->_variations = krys::move(variations);
    _instances.push_back(instance);
    return instance;
  }

  uint32 FreeTypeFace::UnitsPerEm() const noexcept
  {
    return _face->units_per_EM;
  }

  bool FreeTypeFace::HasColour() const noexcept
  {
    return FT_HAS_COLOR(_face);
  }

  Glyph FreeTypeFace::GlyphIndex(char32 codePoint) const noexcept
  {
    return static_cast<Glyph>(FT_Get_Char_Index(_face, static_cast<FT_ULong>(codePoint)));
  }

  Glyph FreeTypeFace::GlyphIndex(char32 codePoint, char32 variation) const noexcept
  {
    return static_cast<Glyph>(
      FT_Face_GetCharVariantIndex(_face, static_cast<FT_ULong>(codePoint), static_cast<FT_ULong>(variation)));
  }

  Maybe<List<byte>> FreeTypeFace::OpenTypeTable(uint32 tag) const noexcept
  {
    FT_ULong length = 0;
    if (FT_Load_Sfnt_Table(_face, tag, 0, nullptr, &length) || !length)
    {
      return null;
    }
    List<byte> table(length);
    if (FT_Load_Sfnt_Table(_face, tag, 0, reinterpret_cast<FT_Byte *>(table.data()), &length))
    {
      return null;
    }
    return table;
  }

  namespace
  {
    /// @brief Builds a `Path` from a FreeType outline in font units, scaled to pixels and slanted.
    struct OutlineBuilder
    {
      Path Path {};
      float Scale {1.f};
      float Slant {0.f};
      bool Open {false};

      KRYS_NODISCARD Vec2f Map(const FT_Vector &point) const noexcept
      {
        const float x = static_cast<float>(point.x);
        const float y = static_cast<float>(point.y);
        return {(x + Slant * y) * Scale, -y * Scale};
      }
    };
  }

  FaceMetrics FreeTypeFace::Metrics() const noexcept
  {
    FT_Face face = _face;
    FaceMetrics metrics {.Ascent = static_cast<float>(face->ascender),
                         .Descent = -static_cast<float>(face->descender),
                         .LineGap = static_cast<float>(face->height - face->ascender + face->descender),
                         .UnderlinePosition = static_cast<float>(face->underline_position),
                         .UnderlineThickness = static_cast<float>(face->underline_thickness)};

    // The OS/2 table's typographic metrics when its USE_TYPO_METRICS flag says to use them.
    if (auto *os2 = static_cast<TT_OS2 *>(FT_Get_Sfnt_Table(face, FT_SFNT_OS2));
        os2 && os2->version != 0xFFFF)
    {
      constexpr FT_UShort useTypoMetrics = 1 << 7;
      if (os2->fsSelection & useTypoMetrics)
      {
        metrics.Ascent = static_cast<float>(os2->sTypoAscender);
        metrics.Descent = -static_cast<float>(os2->sTypoDescender);
        metrics.LineGap = static_cast<float>(os2->sTypoLineGap);
      }
      metrics.CapHeight = static_cast<float>(os2->sCapHeight);
      metrics.XHeight = static_cast<float>(os2->sxHeight);
    }
    return metrics;
  }

  Maybe<PointF> FreeTypeFace::VerticalOrigin(Glyph glyph) const noexcept
  {
    if (FT_Load_Glyph(_face, glyph,
                      FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP | FT_LOAD_VERTICAL_LAYOUT))
    {
      return null;
    }
    // How far the ink is from each origin. A font without metrics of its own for this has its glyphs' ink in
    // the middle of their advances, which FreeType only gives in some formats.
    const auto &metrics = _face->glyph->metrics;
    const auto top =
      FT_HAS_VERTICAL(_face) ? metrics.vertBearingY : (metrics.vertAdvance - metrics.height) / 2;
    return PointF(static_cast<float>(metrics.horiBearingX - metrics.vertBearingX),
                  static_cast<float>(metrics.horiBearingY + top));
  }

  Maybe<RectF> FreeTypeFace::GlyphBounds(Glyph glyph, const SyntheticStyle &synthetic) const noexcept
  {
    if (FT_Load_Glyph(_face, glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP))
    {
      return null;
    }

    // A synthetic style changes the outline, so its bounds are measured after it, as it's drawn.
    FT_GlyphSlot slot = _face->glyph;
    if ((synthetic.Bold || synthetic.Oblique) && slot->format == FT_GLYPH_FORMAT_OUTLINE)
    {
      FT_Outline &outline = slot->outline;
      if (synthetic.Bold)
      {
        // In font units, the em is the units per em.
        FT_Outline_Embolden(&outline, static_cast<FT_Pos>(static_cast<float>(_face->units_per_EM)
                                                          * SyntheticStyle::BoldStrength));
      }
      if (synthetic.Oblique)
      {
        // x moves right by the slant times y, y pointing up.
        FT_Matrix slant {.xx = 0x10000,
                         .xy = static_cast<FT_Fixed>(std::lround(SyntheticStyle::ObliqueSlant * 65'536.f)),
                         .yx = 0,
                         .yy = 0x10000};
        FT_Outline_Transform(&outline, &slant);
      }
      FT_BBox box {};
      FT_Outline_Get_CBox(&outline, &box);
      return RectF(static_cast<float>(box.xMin), static_cast<float>(box.yMax),
                   static_cast<float>(box.xMax - box.xMin), static_cast<float>(box.yMax - box.yMin));
    }

    const auto &metrics = slot->metrics;
    return RectF(static_cast<float>(metrics.horiBearingX), static_cast<float>(metrics.horiBearingY),
                 static_cast<float>(metrics.width), static_cast<float>(metrics.height));
  }

  Maybe<float> FreeTypeFace::GlyphAdvance(Glyph glyph, GlyphOrientation orientation) const noexcept
  {
    FT_Int32 flags = FT_LOAD_NO_SCALE;
    if (orientation == GlyphOrientation::Vertical)
    {
      flags |= FT_LOAD_VERTICAL_LAYOUT;
    }
    FT_Fixed advance = 0;
    if (FT_Get_Advance(_face, glyph, flags, &advance))
    {
      return null;
    }
    return static_cast<float>(advance);
  }

  Path FreeTypeFace::GlyphOutline(Glyph glyph, float size, const SyntheticStyle &synthetic) const noexcept
  {
    FT_Face face = _face;
    if (!(size > 0.f) || !std::isfinite(size)
        || FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING | FT_LOAD_NO_BITMAP)
        || face->glyph->format != FT_GLYPH_FORMAT_OUTLINE)
    {
      return {};
    }

    FT_Outline &outline = face->glyph->outline;
    if (synthetic.Bold)
    {
      // In font units, the em is the units per em.
      const auto strength =
        static_cast<FT_Pos>(static_cast<float>(face->units_per_EM) * SyntheticStyle::BoldStrength);
      FT_Outline_Embolden(&outline, strength);
    }

    OutlineBuilder builder {.Path = {},
                            .Scale = size / static_cast<float>(face->units_per_EM),
                            .Slant = synthetic.Oblique ? SyntheticStyle::ObliqueSlant : 0.f,
                            .Open = false};
    FT_Outline_Funcs functions {};
    functions.move_to = [](const FT_Vector *to, void *user)
    {
      auto &b = *static_cast<OutlineBuilder *>(user);
      if (b.Open)
      {
        b.Path.Close();
      }
      b.Path.MoveTo(b.Map(*to));
      b.Open = true;
      return 0;
    };
    functions.line_to = [](const FT_Vector *to, void *user)
    {
      auto &b = *static_cast<OutlineBuilder *>(user);
      b.Path.LineTo(b.Map(*to));
      return 0;
    };
    functions.conic_to = [](const FT_Vector *control, const FT_Vector *to, void *user)
    {
      auto &b = *static_cast<OutlineBuilder *>(user);
      b.Path.QuadTo(b.Map(*control), b.Map(*to));
      return 0;
    };
    functions.cubic_to =
      [](const FT_Vector *control1, const FT_Vector *control2, const FT_Vector *to, void *user)
    {
      auto &b = *static_cast<OutlineBuilder *>(user);
      b.Path.CubicTo(b.Map(*control1), b.Map(*control2), b.Map(*to));
      return 0;
    };
    if (FT_Outline_Decompose(&outline, &functions, &builder))
    {
      return {};
    }
    if (builder.Open)
    {
      builder.Path.Close();
    }
    return krys::move(builder.Path);
  }
}
