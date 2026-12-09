#include "Krystal.Web/Css/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Text/Encodings/Decode.hpp"
#include "Krystal.Text/Encodings/Encode.hpp"
#include "Krystal.Text/Encodings/UTF.hpp"
#include "Krystal.Web/Css/Grid/GridParsing.hpp"
#include "Krystal.Web/Css/Grid/Specified/GridNamedAreaMap.hpp"
#include "Krystal.Web/Css/Syntax/TokenRange.hpp"
#include "Krystal.Web/Css/Values/Parsing/NumberParsing.hpp"
#include "Krystal.Web/Css/Values/Parsing/Properties/PropertyParserState.hpp"
#include "Krystal.Web/Css/Values/Traits/Parse.hpp"
#include "Krystal.Web/Css/Values/Traits/VariantLike.hpp"

namespace krys::web::css::specified
{
  CSSOMString GridTemplateAreas::StringForRow(size_t row) const noexcept
  {
    List<const CSSOMString *> columns(Map.ColumnCount);
    for (const auto &[name, area] : Map.Map)
    {
      if (row >= area.Rows.StartLine() && row < area.Rows.EndLine())
      {
        for (unsigned i = area.Columns.StartLine(); i < area.Columns.EndLine(); i++)
        {
          columns[i] = &name;
        }
      }
    }

    StringBuilder builder;
    bool first = true;
    for (const auto *name : columns)
    {
      if (!first)
      {
        builder.Append(u8' ');
      }
      first = false;

      if (!name)
      {
        builder.Append(u8'.');
      }
      else
      {
        builder.Append(*name);
      }
    }

    return krys::move(builder).ToString();
  }
}

namespace krys::web::css::traits
{
  Maybe<specified::GridTemplateAreas>
    Parse<specified::GridTemplateAreas>::operator()(TokenRange &tokens, PropertyParserState &state,
                                                    const NumberParsingOptions &options) noexcept
  {
    if (css::Parse<keywords::None>(tokens, state, options))
    {
      return specified::GridTemplateAreas {keywords::None {}};
    }

    auto copy = tokens;
    specified::GridNamedAreaMap map;
    do
    {
      auto row = parse_property::ConsumeGridTemplateAreasRow(copy);
      if (!row || !AddRow(map, *row))
      {
        return null;
      }
    } while (copy.Peek().Type() == TokenType::String);

    tokens = copy;
    return specified::GridTemplateAreas {krys::move(map)};
  }
}
