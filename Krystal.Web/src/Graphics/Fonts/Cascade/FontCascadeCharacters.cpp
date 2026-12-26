#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeCharacters.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Text/CaseMapping.hpp"
#include "Krystal.Web/Graphics/Fonts/Font.hpp"
#include <algorithm>
#include <iterator>
#include <ranges>

namespace krys::web
{
  namespace
  {
    struct CodePointRange
    {
      char32 From;
      char32 To;
    };

    /// @brief Whether @p c is in one of @p ranges, which are sorted and don't overlap.
    template <size_t N>
    KRYS_NODISCARD bool IsInRanges(const CodePointRange (&ranges)[N], char32 c) noexcept
    {
      const auto *range =
        std::lower_bound(std::begin(ranges), std::end(ranges), c,
                         [](const CodePointRange &r, char32 value) { return r.To < value; });
      return range != std::end(ranges) && range->From <= c;
    }

    constexpr CodePointRange CJKIdeographs[] = {
      {0x02E80, 0x02FDF}, {0x031C0, 0x031EF}, {0x03400, 0x04DBF}, {0x04E00, 0x09FFF},
      {0x0F900, 0x0FAFF}, {0x20000, 0x2A6DF}, {0x2A700, 0x2B81F}, {0x2F800, 0x2FA1F},
    };

    constexpr CodePointRange CJKIdeographsAndSymbols[] = {
      {0x002C7, 0x002C7}, {0x002CA, 0x002CB}, {0x002D9, 0x002D9}, {0x002EA, 0x002EB}, {0x02020, 0x02021},
      {0x02030, 0x02030}, {0x0203B, 0x0203C}, {0x02042, 0x02042}, {0x02047, 0x02049}, {0x02051, 0x02051},
      {0x020DD, 0x020DE}, {0x02100, 0x02100}, {0x02103, 0x02103}, {0x02105, 0x02105}, {0x02109, 0x0210A},
      {0x02113, 0x02113}, {0x02116, 0x02116}, {0x02121, 0x02121}, {0x0212B, 0x0212B}, {0x0213B, 0x0213B},
      {0x02150, 0x02152}, {0x02156, 0x0215A}, {0x02160, 0x0216B}, {0x02170, 0x0217B}, {0x0217F, 0x0217F},
      {0x02189, 0x02189}, {0x02307, 0x02307}, {0x02312, 0x02312}, {0x023BE, 0x023CC}, {0x023CE, 0x023CE},
      {0x02423, 0x02423}, {0x02460, 0x02492}, {0x0249C, 0x024FF}, {0x025A0, 0x025A2}, {0x025AA, 0x025AB},
      {0x025B1, 0x025B3}, {0x025B6, 0x025B7}, {0x025BC, 0x025BD}, {0x025C0, 0x025C1}, {0x025C6, 0x025C7},
      {0x025C9, 0x025C9}, {0x025CB, 0x025CC}, {0x025CE, 0x025D3}, {0x025E2, 0x025E6}, {0x025EF, 0x025EF},
      {0x02600, 0x02603}, {0x02605, 0x02606}, {0x0260E, 0x0260E}, {0x02616, 0x02617}, {0x02640, 0x02640},
      {0x02642, 0x02642}, {0x02660, 0x0266F}, {0x02672, 0x0267D}, {0x026A0, 0x026A0}, {0x026BD, 0x026BE},
      {0x02713, 0x02713}, {0x0271A, 0x0271A}, {0x0273F, 0x02740}, {0x02756, 0x02756}, {0x02776, 0x0277F},
      {0x02B1A, 0x02B1A}, {0x02E80, 0x02FDF}, {0x02FF0, 0x0302F}, {0x03031, 0x0312F}, {0x03190, 0x031EF},
      {0x03200, 0x04DBF}, {0x04E00, 0x09FFF}, {0x0F860, 0x0F862}, {0x0F900, 0x0FAFF}, {0x0FE10, 0x0FE12},
      {0x0FE19, 0x0FE19}, {0x0FE30, 0x0FE4F}, {0x0FF00, 0x0FF0C}, {0x0FF0E, 0x0FF1A}, {0x0FF1D, 0x0FF1D},
      {0x0FF1F, 0x0FFEF}, {0x1F100, 0x1F100}, {0x1F110, 0x1F129}, {0x1F130, 0x1F149}, {0x1F150, 0x1F169},
      {0x1F170, 0x1F189}, {0x1F200, 0x1F6C5}, {0x20000, 0x2A6DF}, {0x2A700, 0x2B81F}, {0x2F800, 0x2FA1F},
    };

    // The characters other than ideographs set upright in mixed vertical text, in order.
    constexpr CodePointRange UprightInMixedOrientation[] = {
      {0x000A7, 0x000A7}, {0x000A9, 0x000A9}, {0x000AE, 0x000AE}, {0x000B6, 0x000B6}, {0x000BC, 0x000BE},
      {0x002E5, 0x002EB}, {0x01100, 0x011FF}, {0x01401, 0x0167F}, {0x018B0, 0x018FF}, {0x02016, 0x02016},
      {0x02020, 0x02021}, {0x02030, 0x02031}, {0x0203B, 0x0203D}, {0x02042, 0x02042}, {0x02044, 0x02044},
      {0x02047, 0x02049}, {0x02051, 0x02051}, {0x02065, 0x02069}, {0x020DD, 0x020E0}, {0x020E2, 0x020E4},
      {0x02100, 0x02117}, {0x02119, 0x02131}, {0x02133, 0x0213F}, {0x02145, 0x0214A}, {0x0214C, 0x0214D},
      {0x0214F, 0x0218F}, {0x02300, 0x02307}, {0x0230C, 0x0231F}, {0x02322, 0x0232B}, {0x0237D, 0x0239A},
      {0x023B4, 0x023B6}, {0x023BA, 0x023CF}, {0x023D1, 0x023DB}, {0x023E2, 0x024FF}, {0x025A0, 0x02619},
      {0x02620, 0x02767}, {0x02776, 0x02793}, {0x02B12, 0x02B2F}, {0x02B4D, 0x02BFF}, {0x02E80, 0x03007},
      {0x03012, 0x03013}, {0x03020, 0x0302F}, {0x03031, 0x0309F}, {0x030A1, 0x030FB}, {0x030FD, 0x0A4CF},
      {0x0A960, 0x0A97F}, {0x0AC00, 0x0D7FF}, {0x0E000, 0x0FAFF}, {0x0FE10, 0x0FE1F}, {0x0FE30, 0x0FE48},
      {0x0FE50, 0x0FE57}, {0x0FE5F, 0x0FE62}, {0x0FE67, 0x0FE6F}, {0x0FF01, 0x0FF07}, {0x0FF0A, 0x0FF0C},
      {0x0FF0E, 0x0FF19}, {0x0FF1B, 0x0FF1B}, {0x0FF1F, 0x0FF3A}, {0x0FF3C, 0x0FF3C}, {0x0FF3E, 0x0FF3E},
      {0x0FF40, 0x0FF5A}, {0x0FFE0, 0x0FFE2}, {0x0FFE4, 0x0FFE7}, {0x0FFF0, 0x0FFF8}, {0x0FFFD, 0x0FFFD},
      {0x13000, 0x1342F}, {0x1B000, 0x1B0FF}, {0x1D000, 0x1D1FF}, {0x1D300, 0x1D37F}, {0x1F000, 0x1F64F},
      {0x1F680, 0x1F77F}, {0x20000, 0x2FFFD}, {0x30000, 0x3FFFD},
    };

    enum class CodePathKind : uint8
    {
      Complex,
      GlyphOverflow,
    };

    struct CodePathRange
    {
      char32 From;
      char32 To;
      CodePathKind Kind;
    };

    // The characters that need shaping (combining marks, and scripts whose glyphs combine or reorder), and
    // the Latin with stacked diacritics whose glyphs can reach outside the line, in order.
    constexpr CodePathRange CodePathRanges[] = {
      {0x002E5, 0x002E9, CodePathKind::Complex},       // Tone letters.
      {0x00300, 0x0036F, CodePathKind::Complex},       // Combining diacritical marks.
      {0x00591, 0x005BD, CodePathKind::Complex},       // Hebrew marks, but for maqaf.
      {0x005BF, 0x005CF, CodePathKind::Complex},       //
      {0x00600, 0x0109F, CodePathKind::Complex},       // Arabic to Myanmar.
      {0x01100, 0x011FF, CodePathKind::Complex},       // Hangul jamo.
      {0x0135D, 0x0135F, CodePathKind::Complex},       // Ethiopic combining marks.
      {0x01700, 0x018AF, CodePathKind::Complex},       // Tagalog to Mongolian.
      {0x01900, 0x0194F, CodePathKind::Complex},       // Limbu.
      {0x01980, 0x019DF, CodePathKind::Complex},       // New Tai Lue.
      {0x01A00, 0x01CFF, CodePathKind::Complex},       // Buginese to Vedic extensions.
      {0x01DC0, 0x01DFF, CodePathKind::Complex},       // Combining diacritical marks supplement.
      {0x01E00, 0x02000, CodePathKind::GlyphOverflow}, // Latin with stacked diacritics.
      {0x020D0, 0x020FF, CodePathKind::Complex},       // Combining marks for symbols.
      {0x026F9, 0x026F9, CodePathKind::Complex},       // Person with ball, an emoji base.
      {0x02CEF, 0x02CF1, CodePathKind::Complex},       // Coptic combining marks.
      {0x0302A, 0x0302F, CodePathKind::Complex},       // Ideographic and Hangul tone marks.
      {0x03099, 0x0309C, CodePathKind::Complex},       // Kana voiced sound marks.
      {0x0A67C, 0x0A67D, CodePathKind::Complex},       // Old Cyrillic combining marks.
      {0x0A6F0, 0x0A6F1, CodePathKind::Complex},       // Bamum combining marks.
      {0x0A800, 0x0ABFF, CodePathKind::Complex},       // Syloti Nagri to Meetei Mayek.
      {0x0D7B0, 0x0D7FF, CodePathKind::Complex},       // Hangul jamo extended B.
      {0x0FE00, 0x0FE0F, CodePathKind::Complex},       // Variation selectors.
      {0x0FE20, 0x0FE2F, CodePathKind::Complex},       // Combining half marks.
      {0x10A00, 0x10A5F, CodePathKind::Complex},       // Kharoshthi.
      {0x11000, 0x110CF, CodePathKind::Complex},       // Brahmi, Kaithi.
      {0x11100, 0x111DF, CodePathKind::Complex},       // Chakma, Mahajani, Sharada.
      {0x11200, 0x1124F, CodePathKind::Complex},       // Khojki.
      {0x112B0, 0x1137F, CodePathKind::Complex},       // Khudawadi, Grantha.
      {0x11400, 0x114DF, CodePathKind::Complex},       // Newa, Tirhuta.
      {0x11580, 0x1165F, CodePathKind::Complex},       // Siddham, Modi.
      {0x11680, 0x116CF, CodePathKind::Complex},       // Takri.
      {0x11700, 0x11CBF, CodePathKind::Complex},       // Ahom to Marchen.
      {0x1E900, 0x1E95F, CodePathKind::Complex},       // Adlam.
      {0x1F1E6, 0x1F1FF, CodePathKind::Complex},       // Regional indicators.
      {0xE0000, 0xE007F, CodePathKind::Complex},       // Tags.
      {0xE0100, 0xE01EF, CodePathKind::Complex},       // Variation selectors supplement.
    };

    KRYS_NODISCARD Maybe<CodePathKind> CodePathKindOf(char32 c) noexcept
    {
      const auto *range = std::lower_bound(std::begin(CodePathRanges), std::end(CodePathRanges), c,
                                           [](const CodePathRange &r, char32 value) { return r.To < value; });
      if (range != std::end(CodePathRanges) && range->From <= c)
      {
        return range->Kind;
      }
      return null;
    }

    // The punctuation that can take an emphasis mark: the symbols that read as letters or words.
    constexpr char32 EmphasisablePunctuation[] = {
      U'#',
      U'%',
      U'&',
      U'@',
      text::SectionSign,
      text::PilcrowSign,
      text::ArabicPercentSign,
      text::ArabicIndicPerMilleSign,
      text::ArabicIndicPerTenThousandSign,
      text::TironianSignEt,
      text::PerMilleSign,
      text::PerTenThousandSign,
      text::ReversedPilcrowSign,
      text::SwungDash,
      text::PartAlternationMark,
      text::SmallNumberSign,
      text::SmallAmpersand,
      text::SmallPercentSign,
      text::SmallCommercialAt,
      text::FullwidthNumberSign,
      text::FullwidthPercentSign,
      text::FullwidthAmpersand,
      text::FullwidthCommercialAt,
    };

    // The word separators of other scripts, which can't take an emphasis mark either.
    // https://drafts.csswg.org/css-text-3/#word-separator
    constexpr char32 WordSeparators[] = {
      text::EthiopicWordspace,   text::AegeanWordSeparatorLine,       text::AegeanWordSeparatorDot,
      text::UgariticWordDivider, text::TibetanMarkIntersyllabicTsheg, text::TibetanMarkDelimiterTshegBstar,
    };
  }

  TextCodePath CharacterRangeCodePath(utf8_stringview text) noexcept
  {
    static_assert(!text::IsASCII(CodePathRanges[0].From));
    if (text::IsASCII(text))
    {
      return TextCodePath::Simple;
    }
    auto path = TextCodePath::Simple;
    // A zero width joiner after an emoji that can start a sequence makes a sequence, which needs shaping.
    bool afterEmojiSequenceStart = false;
    for (text::CodePointIterator it {text}; !it.AtEnd(); ++it)
    {
      const char32 c = *it;
      if (c == text::ZeroWidthJoiner && afterEmojiSequenceStart)
      {
        return TextCodePath::Complex;
      }
      afterEmojiSequenceStart = false;
      if (const auto kind = CodePathKindOf(c))
      {
        if (*kind == CodePathKind::Complex)
        {
          return TextCodePath::Complex;
        }
        path = TextCodePath::SimpleWithGlyphOverflow;
      }
      else if (c >= 0x1F200)
      {
        if (text::IsEmojiFitzpatrickModifier(c))
        {
          return TextCodePath::Complex;
        }
        afterEmojiSequenceStart = text::IsEmojiGroupCandidate(c);
      }
    }
    return path;
  }

  bool IsUprightInMixedOrientation(char32 c) noexcept
  {
    return IsInRanges(UprightInMixedOrientation, c);
  }

  bool IsCJKIdeograph(char32 c) noexcept
  {
    return IsInRanges(CJKIdeographs, c);
  }

  bool IsCJKIdeographOrSymbol(char32 c) noexcept
  {
    return IsInRanges(CJKIdeographsAndSymbols, c);
  }

  bool CanReceiveTextEmphasis(char32 c) noexcept
  {
    const auto category = text::GetGeneralCategory(c);
    constexpr text::GeneralCategorySet Excluded =
      text::SeparatorCategories
      | text::GeneralCategorySet {text::GeneralCategory::Unassigned, text::GeneralCategory::Control,
                                  text::GeneralCategory::Format};
    if (Excluded.contains(category) || std::ranges::find(WordSeparators, c) != std::end(WordSeparators))
    {
      return false;
    }
    if (text::PunctuationCategories.contains(category))
    {
      return std::ranges::find(EmphasisablePunctuation, c) != std::end(EmphasisablePunctuation);
    }
    return true;
  }

  std::pair<uint32, bool> ExpansionOpportunityCount(utf8_stringview text, text::TextDirection direction,
                                                    ExpansionBehavior expansionBehavior) noexcept
  {
    // An opportunity follows each space, in visual order, and one can be forced at either end or forbidden
    // at the start; two never sit side by side.
    uint32 count = 0;
    bool endsWithOpportunity = expansionBehavior.Left == ExpansionBehavior::Behavior::Forbid;
    if (expansionBehavior.Left == ExpansionBehavior::Behavior::Force)
    {
      ++count;
      endsWithOpportunity = true;
    }

    SmallList<char32, 64> characters;
    for (text::CodePointIterator it {text}; !it.AtEnd(); ++it)
    {
      characters.push_back(*it);
    }
    auto countCharacter = [&](char32 c)
    {
      endsWithOpportunity = TreatAsSpace(c);
      count += endsWithOpportunity ? 1 : 0;
    };
    if (direction == text::TextDirection::LTR)
    {
      std::ranges::for_each(characters, countCharacter);
    }
    else
    {
      std::ranges::for_each(characters | std::views::reverse, countCharacter);
    }

    if (!endsWithOpportunity && expansionBehavior.Right == ExpansionBehavior::Behavior::Force)
    {
      ++count;
      endsWithOpportunity = true;
    }
    else if (endsWithOpportunity && expansionBehavior.Right == ExpansionBehavior::Behavior::Forbid)
    {
      krys_debug_assert(count);
      --count;
      endsWithOpportunity = false;
    }
    return {count, endsWithOpportunity};
  }

  Maybe<char32> Capitalized(char32 c) noexcept
  {
    if (text::IsInGeneralCategory(c, text::MarkCategories))
    {
      return null;
    }
    const char32 upper = text::SimpleUppercase(c);
    if (upper == c)
    {
      return null;
    }
    krys_debug_assert((c <= 0xFFFF) == (upper <= 0xFFFF));
    return upper;
  }

  bool ShouldSynthesizeSmallCaps(bool dontSynthesizeSmallCaps, const Font *nextFont, char32 baseCharacter,
                                 Maybe<char32> capitalizedBase, FontVariantCaps fontVariantCaps,
                                 bool engageAllSmallCapsProcessing) noexcept
  {
    if (fontVariantCaps == FontVariantCaps::Normal || dontSynthesizeSmallCaps || !nextFont)
    {
      return false;
    }
    const bool hasSmallCapsForm = engageAllSmallCapsProcessing
                                    ? !text::IsUnicodeCompatibleASCIIWhitespace(baseCharacter)
                                    : capitalizedBase.has_value();
    return hasSmallCapsForm && !Font::VariantCapsSupportedForSynthesis(fontVariantCaps);
  }
}
