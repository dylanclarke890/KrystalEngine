#include "Krystal.Web/Graphics/Fonts/FontInstance.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCache.hpp"
#include "Krystal.Web/Graphics/Fonts/FontCreationContext.hpp"
#include "Krystal.Web/Graphics/Fonts/FontDescription.hpp"
#include "Krystal.Web/Graphics/Fonts/FontSizeAdjust.hpp"
#include "Krystal.Web/Rendering/Style/RenderStyleConstants.hpp"
#include <hb-ot.h>
#include <hb.h>

namespace krys::web
{
  size_t FontInstance::Hash() const noexcept
  {
    // Equal instances hash alike; the feature lists and palette overrides only count by size, as they rarely
    // tell instances apart.
    return CombineFastHashes(static_cast<const void *>(Face.get()), Size, Synthetic.Bold, Synthetic.Oblique,
                             static_cast<uint8>(Orientation), static_cast<uint8>(WidthVariant),
                             static_cast<uint8>(RenderingMode), FontFaceFeatures.size(),
                             static_cast<const void *>(FeatureValues.get()), Palette.Index,
                             Palette.Overrides.size());
  }

  utf8_string FontInstance::FamilyName() const noexcept
  {
    return Face ? Face->FamilyName() : utf8_string {};
  }

  utf8_string FontInstance::Description() const noexcept
  {
    StringBuilder text;
    text.Append(FamilyName(), u8' ', Size, u8"px");
    if (Synthetic.Bold)
    {
      text.Append(u8" synthetic-bold");
    }
    if (Synthetic.Oblique)
    {
      text.Append(u8" synthetic-oblique");
    }
    return krys::move(text).ToString();
  }

  namespace
  {
    /// @brief The palettes (`CPAL`) of a HarfBuzz face, for resolving `font-palette`.
    class FacePalettes
    {
    private:
      hb_face_t *_face;
      uint32 _count;

    public:
      explicit FacePalettes(hb_face_t *face) noexcept
          : _face(face), _count(face ? hb_ot_color_palette_get_count(face) : 0u)
      {
      }

      KRYS_NODISCARD bool IsEmpty() const noexcept
      {
        return !_count;
      }

      /// @brief The palette @p index stands for. `light` and `dark` are the first palette marked as usable on
      /// that background, and those and integers the face lacks are palette 0, as in Chrome.
      KRYS_NODISCARD uint32 Resolve(const FontPaletteIndex &index) const noexcept
      {
        switch (index.IndexType)
        {
          case FontPaletteIndex::Type::Light:
            return FirstMarked(HB_OT_COLOR_PALETTE_FLAG_USABLE_WITH_LIGHT_BACKGROUND);
          case FontPaletteIndex::Type::Dark:
            return FirstMarked(HB_OT_COLOR_PALETTE_FLAG_USABLE_WITH_DARK_BACKGROUND);
          case FontPaletteIndex::Type::Integer: return index.Integer < _count ? index.Integer : 0u;
        }
        return 0u;
      }

      /// @brief How many colours palette @p palette has.
      KRYS_NODISCARD uint32 EntryCount(uint32 palette) const noexcept
      {
        return hb_ot_color_palette_get_colors(_face, palette, 0, nullptr, nullptr);
      }

    private:
      KRYS_NODISCARD uint32 FirstMarked(hb_ot_color_palette_flags_t flag) const noexcept
      {
        for (uint32 palette = 0; palette < _count; ++palette)
        {
          if (hb_ot_color_palette_get_flags(_face, palette) & flag)
          {
            return palette;
          }
        }
        return 0u;
      }
    };

    /// @brief The palette @p description's `font-palette` picks from @p palettes, given the
    /// `@font-palette-values` it names (null when no rule gives the family that name).
    KRYS_NODISCARD text::FacePalette PaletteFor(const FacePalettes &palettes,
                                                const FontDescription &description,
                                                const FontPaletteValues *values) noexcept
    {
      text::FacePalette palette;
      switch (description.GetFontPalette().PaletteType)
      {
        case FontPalette::Type::Normal: break;
        case FontPalette::Type::Light:  palette.Index = palettes.Resolve(FontPaletteIndex::Type::Light); break;
        case FontPalette::Type::Dark:   palette.Index = palettes.Resolve(FontPaletteIndex::Type::Dark); break;
        case FontPalette::Type::Custom:
          // An unknown name is `normal`.
          if (!values)
          {
            break;
          }
          if (const auto &base = values->BasePalette())
          {
            palette.Index = palettes.Resolve(*base);
          }
          // Overrides of entries the palette lacks are ignored.
          for (const uint32 entries = palettes.EntryCount(palette.Index);
               const auto &[entry, colour] : values->OverrideColors())
          {
            if (entry < entries)
            {
              const auto [r, g, b, a] = colour.ToColourTypeLossy<SRGBA<uint8>>().Resolved();
              palette.Overrides.push_back({.Index = entry, .R = r, .G = g, .B = b, .A = a});
            }
          }
          break;
      }
      return palette;
    }
  }

  void ApplyFontFaceRules(FontInstance &instance, const FontDescription &description,
                          const FontCreationContext &context) noexcept
  {
    instance.FontFaceFeatures =
      context.FontFaceFeatures() ? *context.FontFaceFeatures() : FontFeatureSettings {};
    instance.FeatureValues = context.GetFontFeatureValues();

    const FacePalettes palettes(instance.Face ? instance.Face->HarfBuzzFace() : nullptr);
    instance.Palette = palettes.IsEmpty() ? text::FacePalette {}
                                          : PaletteFor(palettes, description, context.GetFontPaletteValues());
  }

  void ApplyFontSizeAdjust(FontInstance &instance, const FontSizeAdjust &fontSizeAdjust,
                           float computedSize) noexcept
  {
    if (!fontSizeAdjust.Value || !instance.Size)
    {
      return;
    }

    // The metric grows with the size, so its value at this size gives the size it has the wanted value at.
    const auto font = FontCache::Singleton().FontForInstance(instance);
    const auto aspect = fontSizeAdjust.Resolve(instance.Size, font->GetFontMetrics());
    // FIXME: What a face lacking the metric does is undecided (https://github.com/w3c/csswg-drafts/issues/6384).
    if (!aspect || !*aspect)
    {
      return;
    }
    instance.Size = std::min(computedSize * *fontSizeAdjust.Value / *aspect, MaximumAllowedFontSize);
  }
}
