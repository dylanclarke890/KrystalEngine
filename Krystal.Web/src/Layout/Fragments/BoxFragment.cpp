#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"

#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutBox.hpp"

namespace krys::web::layout
{
  namespace
  {
    void AppendFragmentDump(StringBuilder &builder, const BoxFragment &fragment, const BoxTree &tree,
                            uint32 depth) noexcept
    {
      for (uint32 i = 0; i < depth; ++i)
      {
        builder.Append(u8"  ");
      }
      if (auto *element = fragment.GeneratingBox ? tree.GeneratingElement(*fragment.GeneratingBox) : nullptr)
      {
        builder.Append(element->LocalName());
        if (auto id = element->Id(); !id.empty())
        {
          builder.Append(u8"#");
          builder.Append(id);
        }
      }
      else
      {
        builder.Append(u8"(initial containing block)");
      }
      const auto &rect = fragment.BorderBoxRect;
      builder.Append(u8" at (");
      builder.Append(rect.X().ToFloat());
      builder.Append(u8",");
      builder.Append(rect.Y().ToFloat());
      builder.Append(u8") size ");
      builder.Append(rect.Width().ToFloat());
      builder.Append(u8"x");
      builder.Append(rect.Height().ToFloat());
      builder.Append(u8"\n");
      for (const auto &child : fragment.Children)
      {
        AppendFragmentDump(builder, child, tree, depth + 1);
      }
    }
  }

  utf8_string DumpFragmentTree(const BoxFragment &fragment, const BoxTree &tree) noexcept
  {
    StringBuilder builder;
    AppendFragmentDump(builder, fragment, tree, 0);
    return krys::move(builder).ToString();
  }
}
