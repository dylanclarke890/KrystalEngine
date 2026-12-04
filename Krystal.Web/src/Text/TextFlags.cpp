/*
 * Copyright (C) 2022-2023 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Text/TextFlags.hpp"
#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Web/Graphics/Fonts/FontFeatureValues.hpp"

namespace krys::web
{
  FeaturesMap ComputeFeatureSettingsFromVariants(const FontVariantSettings &variantSettings,
                                                 const RefPtr<FontFeatureValues> &fontFeatureValues) noexcept
  {
    FeaturesMap features;
    auto set = [&](const text::FontTag &tag, int value)
    {
      features.insert_or_assign(tag, value);
    };

    switch (variantSettings.CommonLigatures)
    {
      case FontVariantLigatures::Normal: break;
      case FontVariantLigatures::Yes:
      {
        set(text::ToFontTag("liga"), 1);
        set(text::ToFontTag("clig"), 1);
        break;
      }
      case FontVariantLigatures::No:
      {
        set(text::ToFontTag("liga"), 0);
        set(text::ToFontTag("clig"), 0);
        break;
      }
    }

    switch (variantSettings.DiscretionaryLigatures)
    {
      case FontVariantLigatures::Normal: break;
      case FontVariantLigatures::Yes:    set(text::ToFontTag("dlig"), 1); break;
      case FontVariantLigatures::No:     set(text::ToFontTag("dlig"), 0); break;
    }

    switch (variantSettings.HistoricalLigatures)
    {
      case FontVariantLigatures::Normal: break;
      case FontVariantLigatures::Yes:    set(text::ToFontTag("hlig"), 1); break;
      case FontVariantLigatures::No:     set(text::ToFontTag("hlig"), 0); break;
    }

    switch (variantSettings.ContextualAlternates)
    {
      case FontVariantLigatures::Normal: break;
      case FontVariantLigatures::Yes:    set(text::ToFontTag("calt"), 1); break;
      case FontVariantLigatures::No:     set(text::ToFontTag("calt"), 0); break;
    }

    switch (variantSettings.Position)
    {
      case FontVariantPosition::Normal:      break;
      case FontVariantPosition::Subscript:   set(text::ToFontTag("subs"), 1); break;
      case FontVariantPosition::Superscript: set(text::ToFontTag("sups"), 1); break;
    }

    switch (variantSettings.Caps)
    {
      case FontVariantCaps::Normal:    break;
      case FontVariantCaps::AllSmall:  set(text::ToFontTag("c2sc"), 1); KRYS_FALLTHROUGH;
      case FontVariantCaps::Small:     set(text::ToFontTag("smcp"), 1); break;
      case FontVariantCaps::AllPetite: set(text::ToFontTag("c2pc"), 1); KRYS_FALLTHROUGH;
      case FontVariantCaps::Petite:    set(text::ToFontTag("pcap"), 1); break;
      case FontVariantCaps::Unicase:   set(text::ToFontTag("unic"), 1); break;
      case FontVariantCaps::Titling:   set(text::ToFontTag("titl"), 1); break;
    }

    switch (variantSettings.NumericFigure)
    {
      case FontVariantNumericFigure::Normal:          break;
      case FontVariantNumericFigure::LiningNumbers:   set(text::ToFontTag("lnum"), 1); break;
      case FontVariantNumericFigure::OldStyleNumbers: set(text::ToFontTag("onum"), 1); break;
    }

    switch (variantSettings.NumericSpacing)
    {
      case FontVariantNumericSpacing::Normal:              break;
      case FontVariantNumericSpacing::ProportionalNumbers: set(text::ToFontTag("pnum"), 1); break;
      case FontVariantNumericSpacing::TabularNumbers:      set(text::ToFontTag("tnum"), 1); break;
    }

    switch (variantSettings.NumericFraction)
    {
      case FontVariantNumericFraction::Normal:            break;
      case FontVariantNumericFraction::DiagonalFractions: set(text::ToFontTag("frac"), 1); break;
      case FontVariantNumericFraction::StackedFractions:  set(text::ToFontTag("afrc"), 1); break;
    }

    switch (variantSettings.NumericOrdinal)
    {
      case FontVariantNumericOrdinal::Normal: break;
      case FontVariantNumericOrdinal::Yes:    set(text::ToFontTag("ordn"), 1); break;
    }

    switch (variantSettings.NumericSlashedZero)
    {
      case FontVariantNumericSlashedZero::Normal: break;
      case FontVariantNumericSlashedZero::Yes:    set(text::ToFontTag("zero"), 1); break;
    }

    if (!variantSettings.Alternates.IsNormal())
    {
      const auto &values = variantSettings.Alternates.GetValues();
      if (values.HistoricalForms)
      {
        set(text::ToFontTag("hist"), 1);
      }

      if (fontFeatureValues)
      {
        auto lookupTags = [](const CSSOMString &name,
                             const FontFeatureValues::Tags &tags) -> Span<const uint32>
        {
          auto found = tags.find(name);
          if (found == tags.end())
          {
            return {};
          }

          return found->second;
        };

        auto addFeatureTagWithValue = [&](const Maybe<CSSOMString> &name, const FontFeatureValues::Tags &tags,
                                          const text::FontTag &codename)
        {
          if (!name)
          {
            return;
          }

          for (uint32 value : lookupTags(*name, tags))
          {
            if (value < 1 || value > 99)
            {
              continue;
            }

            set(codename, static_cast<int>(value));
          }
        };

        // https://www.w3.org/TR/css-fonts-4/#multi-value-features
        auto makeTag = [](uint32 value, Array<char, 2> codename)
        {
          char rightDigit = static_cast<char>('0' + (value % 10));
          char leftDigit = static_cast<char>('0' + (value / 10));
          return text::FontTag {codename[0], codename[1], leftDigit, rightDigit};
        };

        // For styleset and character-variant, the tag name itself is the actual conveyor of information.
        auto addFeatureTags =
          [&](const List<CSSOMString> &names, const FontFeatureValues::Tags &tags, Array<char, 2> codename)
        {
          for (const auto &name : names)
          {
            for (uint32 value : lookupTags(name, tags))
            {
              if (value < 1 || value > 99)
              {
                continue;
              }

              set(makeTag(value, codename), 1);
            }
          }
        };

        addFeatureTags(values.Styleset, fontFeatureValues->Styleset(), {'s', 's'});
        addFeatureTags(values.CharacterVariant, fontFeatureValues->CharacterVariant(), {'c', 'v'});
        addFeatureTagWithValue(values.Stylistic, fontFeatureValues->Stylistic(), text::ToFontTag("salt"));

        // "swash" feature sets 2 flags.
        addFeatureTagWithValue(values.Swash, fontFeatureValues->Swash(), text::ToFontTag("swsh"));
        addFeatureTagWithValue(values.Swash, fontFeatureValues->Swash(), text::ToFontTag("cswh"));

        addFeatureTagWithValue(values.Ornaments, fontFeatureValues->Ornaments(), text::ToFontTag("ornm"));
        addFeatureTagWithValue(values.Annotation, fontFeatureValues->Annotation(), text::ToFontTag("nalt"));
      }
    }

    switch (variantSettings.EastAsianVariant)
    {
      case FontVariantEastAsianVariant::Normal:      break;
      case FontVariantEastAsianVariant::Jis78:       set(text::ToFontTag("jp78"), 1); break;
      case FontVariantEastAsianVariant::Jis83:       set(text::ToFontTag("jp83"), 1); break;
      case FontVariantEastAsianVariant::Jis90:       set(text::ToFontTag("jp90"), 1); break;
      case FontVariantEastAsianVariant::Jis04:       set(text::ToFontTag("jp04"), 1); break;
      case FontVariantEastAsianVariant::Simplified:  set(text::ToFontTag("smpl"), 1); break;
      case FontVariantEastAsianVariant::Traditional: set(text::ToFontTag("trad"), 1); break;
    }

    switch (variantSettings.EastAsianWidth)
    {
      case FontVariantEastAsianWidth::Normal:       break;
      case FontVariantEastAsianWidth::Full:         set(text::ToFontTag("fwid"), 1); break;
      case FontVariantEastAsianWidth::Proportional: set(text::ToFontTag("pwid"), 1); break;
    }

    switch (variantSettings.EastAsianRuby)
    {
      case FontVariantEastAsianRuby::Normal: break;
      case FontVariantEastAsianRuby::Yes:    set(text::ToFontTag("ruby"), 1); break;
    }

    return features;
  }
}

namespace krys
{
  size_t FastHash<web::FontVariantAlternatesValues>::operator()(
    const web::FontVariantAlternatesValues &key) const noexcept
  {
    auto hashString = [](const Maybe<web::CSSOMString> &string) -> size_t
    {
      return string ? krys::CombineFastHashes(true, *string) : krys::CombineFastHashes(false);
    };
    auto hashList = [](const List<web::CSSOMString> &list) -> size_t
    {
      size_t seed = list.size();
      for (const auto &string : list)
      {
        seed = krys::CombineFastHashes(seed, string);
      }
      return seed;
    };
    return krys::CombineFastHashes(key.HistoricalForms, hashString(key.Stylistic), hashList(key.Styleset),
                                   hashList(key.CharacterVariant), hashString(key.Swash),
                                   hashString(key.Ornaments), hashString(key.Annotation));
  }

  size_t
    FastHash<web::FontVariantAlternates>::operator()(const web::FontVariantAlternates &key) const noexcept
  {
    if (key.IsNormal())
    {
      return krys::CombineFastHashes(false);
    }
    return krys::CombineFastHashes(true, key.GetValues());
  }
}
