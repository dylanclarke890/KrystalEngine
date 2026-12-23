#pragma once

#include "catch2/catch_test_macros.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Web.Tests/CSS/ResolverTestUtils.hpp"
#include "Krystal.Web.Tests/Layout/LayoutTestUtils.hpp"
#include "Krystal.Web/Layout/FormattingContexts/Block/BlockLayout.hpp"
#include "Krystal.Web/Layout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/Layout/Fragments/SVGResource.hpp"
#include "Krystal.Web/Layout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/Layout/LayoutTree/BoxTree.hpp"
#include "Krystal.Web/Layout/LayoutTree/LayoutElementBox.hpp"
#include <algorithm>
#include <cmath>
#include <format>
#include <numbers>
#include <string>

namespace krys::web::layout::tests
{
  /// @brief A document laid out, whose SVG fragments are found by their elements' ids.
  class SVGFixture
  {
  private:
    /// @brief What the document is shown in, if that isn't another's.
    Maybe<css::tests::ResolverFixture> _fixture;
    Ref<Document> _document;
    BoxTree _tree;
    BoxFragment _root;

  public:
    explicit SVGFixture(utf8_stringview body) noexcept
        : _fixture(std::in_place, AhemDocument(u8"", body)), _document(_fixture->Document),
          _tree(BuildTree(*_document)), _root(LayoutBoxTree(_tree, LayoutSize(800_lu, 600_lu)))
    {
    }

    explicit SVGFixture(Document &document) noexcept
        : _document(ShareRef(document)), _tree(BuildTree(document)),
          _root(LayoutBoxTree(_tree, LayoutSize(800_lu, 600_lu)))
    {
    }

    /// @brief The first fragment of an element with @p id.
    KRYS_NODISCARD const SVGFragment &operator[](utf8_stringview id) const noexcept
    {
      const auto *found = Find(_root, id);
      REQUIRE(found);
      return *found;
    }

    KRYS_NODISCARD const BoxTree &Tree() const noexcept
    {
      return _tree;
    }

    KRYS_NODISCARD const BoxFragment &Root() const noexcept
    {
      return _root;
    }

    /// @brief What the element with @p id refers to, by id.
    KRYS_NODISCARD std::string ReferencesOf(utf8_stringview id) const noexcept
    {
      const auto &fragment = (*this)[id];
      auto dump = fragment.References ? EffectsDump(fragment.References->Effects) : std::string {};
      auto append = [&](const char *name, const SVGFragment *reference)
      {
        if (reference)
        {
          dump += std::format("{}{}={}", dump.empty() ? "" : " ", name, IdOf(*reference));
        }
      };
      if (const auto *references = fragment.References.get())
      {
        append("fill", references->Fill);
        append("stroke", references->Stroke);
        append("start", references->MarkerStart);
        append("mid", references->MarkerMid);
        append("end", references->MarkerEnd);
      }
      if (fragment.Resource && HoldsAlternative<SVGPattern>(fragment.Resource->Value))
      {
        append("content", std::get<SVGPattern>(fragment.Resource->Value).Content);
      }
      return dump;
    }

    /// @brief What the effects of the box of the element with @p id refer to, by id, if it isn't an SVG
    /// element's or is an outermost `<svg>`'s.
    KRYS_NODISCARD std::string BoxEffectsOf(utf8_stringview id) const noexcept
    {
      auto element = _document->GetElementById(id);
      REQUIRE(element);
      for (const auto &[box, effects] : _root.BoxEffects->ByBox)
      {
        if (_tree.GeneratingElement(*box) == element.get())
        {
          return EffectsDump(effects);
        }
      }
      return "";
    }

    /// @brief What the images of the `<filter>` with @p id draw, by id, if it's elements.
    KRYS_NODISCARD std::string FilterImagesOf(utf8_stringview id) const noexcept
    {
      std::string dump;
      for (const auto &image : std::get<SVGFilter>((*this)[id].Resource->Value).Images)
      {
        dump += std::format("{}{}:{}", dump.empty() ? "" : " ", image.Primitive,
                            image.Element ? IdOf(*image.Element) : "none");
      }
      return dump;
    }

    /// @brief The markers on the shape with @p id, and what places each.
    KRYS_NODISCARD std::string MarkersOf(utf8_stringview id) const noexcept
    {
      std::string dump;
      auto round = [](double value)
      {
        // Without a -0.
        return std::round(value * 100) / 100 + 0.0;
      };
      for (const auto &[marker, transform] : SVGMarkersOf((*this)[id]))
      {
        dump += std::format("{} [{:.2f} {:.2f} {:.2f} {:.2f} {:.2f} {:.2f}]\n", IdOf(*marker),
                            round(transform.A()), round(transform.B()), round(transform.C()),
                            round(transform.D()), round(transform.E()), round(transform.F()));
      }
      return dump;
    }

    /// @brief The text of the `<text>` with @p id: each run of characters that follow one another, and where
    /// it starts and ends. After that, how far they're turned clockwise (`@`) from running to the right,
    /// stretched (`*`), and their alphabetic baseline is below the text position (`v`), if at all. Spaces are
    /// shown as underscores.
    KRYS_NODISCARD std::string TextOf(utf8_stringview id) const noexcept
    {
      auto round = [](double value)
      {
        // Without a -0.
        return std::round(value * 100) / 100 + 0.0;
      };
      REQUIRE((*this)[id].Text);
      const auto &text = *(*this)[id].Text;
      const auto &style = text.Block.GeneratingBox->Style();
      auto lineAngle = style.GetWritingMode().IsHorizontal()     ? 0.f
                       : style.GetWritingMode().IsLineOverLeft() ? -90.f
                                                                 : 90.f;
      auto point = [&](double x, double y)
      {
        return std::format("{},{}", round(x), round(y));
      };

      struct Piece
      {
        std::string Text;
        std::string Start;
        std::string End;
        std::string Rest;
      };

      List<Piece> pieces;
      for (const auto &run : text.Runs)
      {
        const auto &fragment = text.FragmentOf(run);
        for (const auto &character : run.Characters)
        {
          auto shown =
            utf8_string(fragment.RenderedText).substr(character.Start, character.End - character.Start);
          std::ranges::replace_if(shown, krys::text::IsASCIIWhitespace<char8>, u8'_');
          auto piece = Piece {.Text = css::tests::ToNarrow(shown),
                              .Rest = character.IsHidden      ? " off"
                                      : character.IsTruncated ? " cut"
                                                              : ""};
          if (!character.IsHidden)
          {
            auto angle = std::remainder(character.Angle + lineAngle, 360.f);
            auto radians = angle * std::numbers::pi / 180;
            auto isRightToLeft = fragment.Direction == krys::text::TextDirection::RTL;
            auto advance = (isRightToLeft ? -1 : 1) * character.Width * character.Stretch / text.Zoom;
            auto [x, y] = std::pair(character.Position.X(), character.Position.Y());
            piece.Start = point(x, y);
            piece.End = point(x + advance * std::cos(radians), y + advance * std::sin(radians));
            piece.Rest += round(angle) != 0 ? std::format(" @{}", round(angle)) : "";
            piece.Rest += round(character.Stretch) != 1 ? std::format(" *{}", round(character.Stretch)) : "";
            auto baseline = text.Boxes[run.Box].Baseline;
            piece.Rest += round(baseline) != 0 ? std::format(" v{}", round(baseline)) : "";
          }
          if (!pieces.empty() && pieces.back().Rest == piece.Rest && pieces.back().End == piece.Start)
          {
            pieces.back().Text += piece.Text;
            pieces.back().End = piece.End;
            continue;
          }
          pieces.push_back(krys::move(piece));
        }
      }
      std::string dump;
      for (const auto &piece : pieces)
      {
        dump += (dump.empty() ? "" : " | ") + piece.Text
                + (piece.Start.empty() ? "" : " " + piece.Start + ">" + piece.End) + piece.Rest;
      }
      return dump;
    }

    /// @brief The object bounding box of the element with @p id.
    KRYS_NODISCARD std::string BoundsOf(utf8_stringview id) const noexcept
    {
      const auto &box = (*this)[id].ObjectBoundingBox;
      auto round = [](double value)
      {
        return std::round(value * 100) / 100 + 0.0;
      };
      return box ? std::format("{},{} {}x{}", round(box->X()), round(box->Y()), round(box->Width()),
                               round(box->Height()))
                 : "none";
    }

  private:
    KRYS_NODISCARD static BoxTree BuildTree(Document &document) noexcept
    {
      (void)document.UpdateLayout();
      return BoxTree::Build(document);
    }

    KRYS_NODISCARD std::string EffectsDump(const SVGEffects &effects) const noexcept
    {
      std::string dump;
      if (effects.ClipPath)
      {
        dump += "clip=" + IdOf(*effects.ClipPath);
      }
      for (const auto *mask : effects.Masks)
      {
        dump += (dump.empty() ? "mask=" : " mask=") + (mask ? IdOf(*mask) : "none");
      }
      for (const auto *filter : effects.Filters)
      {
        dump += (dump.empty() ? "filter=" : " filter=") + (filter ? IdOf(*filter) : "none");
      }
      return dump;
    }

    KRYS_NODISCARD std::string IdOf(const SVGFragment &fragment) const noexcept
    {
      return css::tests::ToNarrow(_tree.GeneratingElement(*fragment.GeneratingBox)->IdForStyleResolution());
    }

    KRYS_NODISCARD const SVGFragment *Find(const BoxFragment &fragment, utf8_stringview id) const noexcept
    {
      const auto *found = fragment.SVG ? Find(fragment.SVG->Content, id) : nullptr;
      for (const auto &child : fragment.Children)
      {
        found = found ? found : Find(child, id);
      }
      return found;
    }

    KRYS_NODISCARD const SVGFragment *Find(const SVGFragment &fragment, utf8_stringview id) const noexcept
    {
      if (IdOf(fragment) == css::tests::ToNarrow(id))
      {
        return &fragment;
      }
      const auto *found = fragment.ForeignContent ? Find(*fragment.ForeignContent, id) : nullptr;
      for (const auto &child : fragment.Children)
      {
        found = found ? found : Find(child, id);
      }
      return found;
    }
  };
}
