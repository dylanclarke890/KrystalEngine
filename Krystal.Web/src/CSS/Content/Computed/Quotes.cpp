#include "Krystal.Web/CSS/Content/Computed/Quotes.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/CSS/Values/Modifiers/Separated.hpp"

#include "Krystal.Web/CSS/Cascade/ComputedStyle/Builder/ComputationContext.hpp"
#include "Krystal.Web/CSS/Content/Specified/Quotes.hpp"

namespace krys::web::css::computed
{
  namespace
  {
    KRYS_NODISCARD const CSSOMString &EmptyString() noexcept
    {
      static const CSSOMString empty;
      return empty;
    }
  }

  const CSSOMString &Quotes::OpenQuote(unsigned index) const noexcept
  {
    return krys::SwitchOn(
      _value,
      [&](const Data &data) -> const CSSOMString &
      {
        auto i = index * 2;

        if (i < data.size())
        {
          return data[i];
        }
        return data[data.size() - 2];
      },
      [&](const auto &) -> const CSSOMString & { return EmptyString(); });
  }

  const CSSOMString &Quotes::CloseQuote(unsigned index) const noexcept
  {
    return krys::SwitchOn(
      _value,
      [&](const Data &data) -> const CSSOMString &
      {
        auto i = (index * 2) + 1;

        if (i < data.size())
        {
          return data[i];
        }
        return data[data.size() - 1];
      },
      [&](const auto &) -> const CSSOMString & { return EmptyString(); });
  }
}

namespace krys::web::css::traits
{
  computed::Quotes ToComputed<computed::Quotes>::operator()(const specified::Quotes &value) noexcept
  {
    return krys::SwitchOn(
      value,
      [](const SpaceSeparated<SmallList<specified::QuotePair, 0>> &pairs) -> computed::Quotes
      {
        List<CSSOMString> strings;
        for (const auto &pair : pairs)
        {
          strings.push_back(pair.Open());
          strings.push_back(pair.Close());
        }
        return computed::Quotes::Data(std::from_range, strings);
      },
      [](auto keyword) -> computed::Quotes { return keyword; });
  }
}
