#include "Krystal.Web/CSS/Cascade/ComputedStyle/Storage/MultiColData.hpp"
#include "Krystal.Web/CSS/CSS2/Used/ZIndex.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"

namespace krys::web::css::computed
{
  MultiColData::MultiColData() noexcept
      : ColumnCount(css::computed::InitialColumnCount()),
        ColumnFill(ToUnderlying(css::computed::InitialColumnFill())),
        ColumnSpan(ToUnderlying(css::computed::InitialColumnSpan())),
        ColumnWidth(css::computed::InitialColumnWidth()),
        ColumnRule(ColumnRuleValues {.Color = css::computed::InitialColumnRuleColor(),
                                     .Style = ToUnderlying(css::computed::InitialColumnRuleStyle()),
                                     .Width = css::computed::InitialColumnRuleWidth()})
  {
  }

  MultiColData::MultiColData(const MultiColData &other) noexcept
      : RefCounted(), ColumnCount(other.ColumnCount), ColumnFill(other.ColumnFill),
        ColumnSpan(other.ColumnSpan), ColumnWidth(other.ColumnWidth), ColumnRule(other.ColumnRule)
  {
  }

  Ref<MultiColData> MultiColData::Create() noexcept
  {
    return AdoptRef(*new MultiColData);
  }

  Ref<MultiColData> MultiColData::Copy() const noexcept
  {
    return AdoptRef(*new MultiColData(*this));
  }

  bool MultiColData::operator==(const MultiColData &other) const noexcept
  {
    return ColumnCount == other.ColumnCount && ColumnFill == other.ColumnFill
           && ColumnSpan == other.ColumnSpan && ColumnWidth == other.ColumnWidth
           && ColumnRule == other.ColumnRule;
  }
}
