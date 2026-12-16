#pragma once

#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Web/CSS/Borders/Computed/BorderStyle.hpp"
#include "Krystal.Web/CSS/Borders/Computed/LineWidth.hpp"
#include "Krystal.Web/CSS/Color/Computed/Color.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnCount.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnFill.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnSpan.hpp"
#include "Krystal.Web/CSS/Multicol/Computed/ColumnWidth.hpp"

namespace krys::web
{
  /// @brief Computed style storage, shared until written (`DataRef`).
  class StyleMultiColData final : public RefCounted<StyleMultiColData>
  {
  public:
    struct ColumnRuleValues
    {
      css::computed::Color Color;
      uint8 Style : EnumBitWidth<css::computed::BorderStyle>;
      css::computed::LineWidth Width;

      KRYS_NODISCARD bool operator==(const ColumnRuleValues &) const noexcept = default;
    };

    css::computed::ColumnCount ColumnCount;
    uint8 ColumnFill : EnumBitWidth<css::computed::ColumnFill>;
    uint8 ColumnSpan : EnumBitWidth<css::computed::ColumnSpan>;
    css::computed::ColumnWidth ColumnWidth;
    ColumnRuleValues ColumnRule;

    KRYS_NODISCARD static Ref<StyleMultiColData> Create() noexcept;

    KRYS_NODISCARD Ref<StyleMultiColData> Copy() const noexcept;

    KRYS_NODISCARD bool operator==(const StyleMultiColData &) const noexcept;

  private:
    StyleMultiColData() noexcept;

    StyleMultiColData(const StyleMultiColData &other) noexcept;
  };
}
