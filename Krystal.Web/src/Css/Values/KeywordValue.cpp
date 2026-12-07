#include "Krystal.Web/Css/Values/KeywordValue.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Values/GlobalKeyword.hpp"

namespace krys::web::css
{
  namespace
  {
    constexpr Array<ValueId, 11> PooledKeywords {
      ValueId::Initial,
      ValueId::Inherit,
      ValueId::Unset,
      ValueId::Revert,
      ValueId::RevertLayer,
      // The system fonts, whose order `IsSystemFontShorthand` relies on.
      ValueId::Caption,
      ValueId::Icon,
      ValueId::Menu,
      ValueId::MessageBox,
      ValueId::SmallCaption,
      ValueId::StatusBar,
    };
  }

  KeywordValue::KeywordValue(css::ValueId keyword, bool isImplicitInitialValue) noexcept
      : Value(ValueType::Keyword)
  {
    _header.Keyword = keyword;
    _header.IsImplicitInitialValue = isImplicitInitialValue;
    MakeStatic();
  }

  Ref<KeywordValue> KeywordValue::Create(css::ValueId keyword) noexcept
  {
    static const auto values = []
    {
      Array<KeywordValue *, PooledKeywords.size()> pool {};
      for (auto i = 0uz; i < pool.size(); ++i)
      {
        pool[i] = new KeywordValue(PooledKeywords[i], false);
      }
      return pool;
    }();

    krys_debug_assert(IsGlobalKeyword(keyword) || parse_property::IsSystemFontShorthand(keyword));
    for (auto *value : values)
    {
      if (value->_header.Keyword == keyword)
      {
        return ShareRef(*value);
      }
    }
    krys_unreachable();
  }

  Ref<KeywordValue> KeywordValue::ImplicitInitialValue() noexcept
  {
    static auto *value = new KeywordValue(css::ValueId::Initial, true);
    return ShareRef(*value);
  }

  CSSOMString KeywordValue::CustomCSSText(const SerialisationContext &) const noexcept
  {
    return CSSOMString(ToString(_header.Keyword));
  }

  bool KeywordValue::AddDerivedHash(size_t &seed) const noexcept
  {
    seed = CombineFastHashes(seed, _header.Keyword);
    return true;
  }
}
