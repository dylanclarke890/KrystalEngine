#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/StyleMultiColData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web
{
  StyleMultiColData::StyleMultiColData() noexcept
      : ColumnCount(css::computed::InitialColumnCount()),
        ColumnFill(ToUnderlying(css::computed::InitialColumnFill())),
        ColumnSpan(ToUnderlying(css::computed::InitialColumnSpan())),
        ColumnWidth(css::computed::InitialColumnWidth()),
        ColumnRule(ColumnRuleValues {.Color = css::computed::InitialColumnRuleColor(),
                                     .Style = ToUnderlying(css::computed::InitialColumnRuleStyle()),
                                     .Width = css::computed::InitialColumnRuleWidth()})
  {
  }

  StyleMultiColData::StyleMultiColData(const StyleMultiColData &other) noexcept
      : RefCounted(), ColumnCount(other.ColumnCount), ColumnFill(other.ColumnFill),
        ColumnSpan(other.ColumnSpan), ColumnWidth(other.ColumnWidth), ColumnRule(other.ColumnRule)
  {
  }

  Ref<StyleMultiColData> StyleMultiColData::Create() noexcept
  {
    return AdoptRef(*new StyleMultiColData);
  }

  Ref<StyleMultiColData> StyleMultiColData::Copy() const noexcept
  {
    return AdoptRef(*new StyleMultiColData(*this));
  }

  bool StyleMultiColData::operator==(const StyleMultiColData &other) const noexcept
  {
    return ColumnCount == other.ColumnCount && ColumnFill == other.ColumnFill
           && ColumnSpan == other.ColumnSpan && ColumnWidth == other.ColumnWidth
           && ColumnRule == other.ColumnRule;
  }
}
