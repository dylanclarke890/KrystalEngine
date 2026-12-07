#include "Krystal.Web/Css/Modules/Grid/Specified/GridTemplateAreas.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"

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

namespace krys::web::css
{
  template struct SpecifiedType<specified::GridTemplateAreas>;
}
