#include "Krystal.Web/BoxLayout/SVG/SVGTextLayout.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Strings/Unicode.hpp"
#include "Krystal.Paint/PathMeasure.hpp"
#include "Krystal.Text/TextBreakIterator.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGFragment.hpp"
#include "Krystal.Web/BoxLayout/Fragments/SVGTextFragment.hpp"
#include "Krystal.Web/BoxLayout/LayoutBoxTree.hpp"
#include "Krystal.Web/BoxLayout/SVG/SVGLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/SVGTextBoxes.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascade.hpp"
#include "Krystal.Web/Graphics/TextRuns/TextRun.hpp"
#include "Krystal.Web/Painting/Effects/TransformOperationData.hpp"
#include "Krystal.Web/SVG/Elements/SVGGeometryElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextPathElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGTextPositioningElement.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include "Krystal.Web/SVG/SVGLengthList.hpp"
#include "Krystal.Web/SVG/SVGNumberList.hpp"
#include "Krystal.Web/SVG/SVGPathData.hpp"
#include "Krystal.Web/SVG/UrlReferences.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>

namespace krys::web::layout
{
  namespace
  {
    constexpr size_t NoSVGTextIndex = std::numeric_limits<size_t>::max();
    constexpr utf8_stringview Ellipsis = u8"\u2026";

    /// @brief The point in user space that's @p point along a line in @p writingMode, and under it.
    KRYS_NODISCARD PointF SVGPointFromLine(PointF point, WritingMode writingMode) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return point;
      }
      return writingMode.IsLineOverLeft() ? PointF(point.Y(), -point.X()) : PointF(-point.Y(), point.X());
    }

    /// @brief The reverse of SVGPointFromLine().
    KRYS_NODISCARD PointF SVGPointToLine(PointF point, WritingMode writingMode) noexcept
    {
      if (writingMode.IsHorizontal())
      {
        return point;
      }
      return writingMode.IsLineOverLeft() ? PointF(-point.Y(), point.X()) : PointF(point.Y(), -point.X());
    }

    /// @brief Whether layout discards @p character, so the positioning attributes don't count it: a soft
    /// hyphen or a bidi control.
    KRYS_NODISCARD bool IsDiscardedSVGCharacter(char32 character) noexcept
    {
      return character == 0x00AD || character == 0x061C || character == 0x200E || character == 0x200F
             || (character >= 0x202A && character <= 0x202E) || (character >= 0x2066 && character <= 0x2069);
    }

    /// @brief The path a `<textPath>` puts its text on.
    /// @see https://svgwg.org/svg2-draft/text.html#TextpathLayoutRules
    struct SVGTextPath
    {
      web::Path Path;
      float Length {0.f};
      float StartOffset {0.f};

      /// @brief Whether it's run along backwards, for text on its right.
      bool IsReversed {false};

      /// @brief Whether it's a single closed subpath, which text goes around once from anywhere.
      bool IsLoop {false};

      /// @brief The point @p distance along it, going the way its text does, and the direction there.
      KRYS_NODISCARD Pair<PointF, float> At(float distance) const noexcept
      {
        auto measure = Path.MeasureAtLength(IsReversed ? Length - distance : distance);
        return {PointF(measure.Point().x, measure.Point().y), measure.Angle() + (IsReversed ? 180.f : 0.f)};
      }

      /// @brief Where text after it goes on from.
      KRYS_NODISCARD PointF End() const noexcept
      {
        if (IsLoop)
        {
          return At(std::fmod(std::fmod(StartOffset, Length) + Length, Length)).first;
        }
        return IsReversed ? Path.PointAtLength(0) : Path.CurrentPoint();
      }
    };

    /// @brief Lays out a `<text>`: CSS gives it lines, whose typographic characters SVG then moves.
    /// @note Positions here are along the lines and under them, whatever the writing mode: a line's own x and
    /// y.
    /// @see https://svgwg.org/svg2-draft/text.html#TextLayoutAlgorithm
    class SVGTextLayout
    {
      KRYS_NON_COPY_MOVABLE(SVGTextLayout);

    private:
      /// @brief An addressable character, which is one that the positioning attributes count.
      /// @see https://svgwg.org/svg2-draft/text.html#TermAddressableCharacter
      struct Character
      {
        const InlineTextBox *TextBox;

        /// @brief Where it is in its text box's content.
        size_t Offset;

        /// @brief Which line it's on.
        size_t Line;

        /// @brief Which `<textPath>` it's in.
        size_t Path;

        /// @brief Whether it's the first of what a user sees as one character.
        bool StartsCluster;

        /// @brief Whether it's a line break that its `white-space` keeps.
        bool IsLineBreak;

        /// @brief Whether it's the first of a text chunk.
        bool StartsChunk {false};

        /// @brief Where its attributes put it, along its line and under it.
        Maybe<float> Along;
        Maybe<float> Under;

        /// @brief How far they shift it, and what's after it.
        float AlongBy {0.f};
        float UnderBy {0.f};

        /// @brief How far they turn it, in degrees.
        float Angle {0.f};
      };

      /// @brief The characters in the box of a text content element or link.
      struct ElementSpan
      {
        const ElementBox *Box;
        const SVGElement *Element;
        size_t Start;
        size_t End;
      };

      /// @brief A text fragment on a line.
      struct Run
      {
        size_t Line;
        size_t Item;
      };

      /// @brief A typographic character on its way to its place, or a line break.
      struct Placement
      {
        /// @brief Which of the text's runs it's in, or none for a line break, and which of its characters it
        /// is.
        size_t Run {NoSVGTextIndex};
        size_t Index {0};

        /// @brief The first addressable character it shows.
        size_t First {0};

        /// @brief Its text position.
        float Along {0.f};
        float Under {0.f};

        /// @brief How far the text position goes past it: backwards if it runs from right to left.
        float Advance {0.f};

        /// @brief The last element whose `textLength` it was adjusted for, which moves it with the rest of
        /// that from then on.
        size_t AdjustedSpan {NoSVGTextIndex};

        KRYS_NODISCARD float Left() const noexcept
        {
          return std::min(Along, Along + Advance);
        }

        KRYS_NODISCARD float Right() const noexcept
        {
          return std::max(Along, Along + Advance);
        }
      };

      SVGFragment &_fragment;
      const BoxTree &_tree;
      SizeF _viewport;
      const ElementBox &_block;
      WritingMode _writingMode;
      bool _isWrapped;
      float _zoom;
      UniquePtr<SVGText> _text {CreateUnique<SVGText>()};

      /// @brief The text boxes with text on the lines, and that, in the order of their content.
      List<const InlineTextBox *> _textBoxes;
      HashMap<const Box *, List<Run>> _runs;

      /// @brief Which of the text's boxes each is, off the first line and on it.
      Array<HashMap<const ElementBox *, size_t>, 2> _boxIndices;

      List<Character> _characters;

      /// @brief Each before the ones in it.
      List<ElementSpan> _spans;
      List<SVGTextPath> _paths;
      List<Placement> _placements;

    public:
      SVGTextLayout(SVGFragment &fragment, const BoxTree &tree, SizeF viewport) noexcept
          : _fragment(fragment), _tree(tree), _viewport(viewport),
            _block(Downcast<ElementBox>(
              *Downcast<ElementBox>(*fragment.GeneratingBox->FirstChild()).FirstChild())),
            _writingMode(_block.Style().GetWritingMode()), _isWrapped(IsSVGTextWrapped(_block.Style())),
            _zoom(_block.Style().UsedZoomForLength().Value)
      {
      }

      void LayOut() noexcept
      {
        _text->Zoom = _zoom;
        LayOutLines({});
        FindCharacters(_block, NoSVGTextIndex);
        ReadAttributes();
        if (auto chunkStarts = FindChunkStarts(); !chunkStarts.empty())
        {
          LayOutLines(krys::move(chunkStarts));
        }
        AddTypographicCharacters();
        if (!_isWrapped)
        {
          // Those in an element go before its own.
          for (auto index = _spans.size(); index-- > 0;)
          {
            ApplyTextLength(index);
          }
        }
        else
        {
          ApplyTextOverflow();
        }
        PlaceChunks();
        PlaceCharacters();
        AddBounds();
        _fragment.Text = krys::move(_text);
      }

    private:
      void LayOutLines(TextChunkStarts chunkStarts) noexcept
      {
        const auto &root = Downcast<InitialContainingBlock>(_block.Parent());
        // Only text that wraps has room to align in: other text overflows its line from its start.
        auto inlineSize =
          _isWrapped
            ? LayoutUnit((_writingMode.IsHorizontal() ? _viewport.Width() : _viewport.Height()) * _zoom)
            : 0_lu;
        _text->Block = LayoutSVGTextLines(_tree, root, inlineSize, krys::move(chunkStarts));
        _runs.clear();
        for (size_t line = 0; line < _text->Block.Lines.size(); ++line)
        {
          const auto &items = _text->Block.Lines[line].Items;
          for (size_t item = 0; item < items.size(); ++item)
          {
            if (Is<InlineTextBox>(*items[item].GeneratingBox) && items[item].TextStart < items[item].TextEnd)
            {
              _runs[items[item].GeneratingBox.get()].push_back({line, item});
            }
          }
        }
        for (auto &[textBox, runs] : _runs)
        {
          std::ranges::sort(runs, {}, [&](const Run &run) { return FragmentOf(run).TextStart; });
        }
      }

      KRYS_NODISCARD const InlineFragment &FragmentOf(const Run &run) const noexcept
      {
        return _text->Block.Lines[run.Line].Items[run.Item];
      }

      /// @brief Where the content that @p fragment shows ends in its text box.
      KRYS_NODISCARD static size_t ContentEndOf(const InlineFragment &fragment) noexcept
      {
        // What's combined upright is one character to the line, and all in the one fragment.
        const auto &textBox = Downcast<InlineTextBox>(*fragment.GeneratingBox);
        return textBox.IsCombined() ? textBox.Content().size() : fragment.TextEnd;
      }

      KRYS_NODISCARD Span<const Run> RunsOf(const InlineTextBox &textBox) const noexcept
      {
        auto runs = _runs.find(&textBox);
        return runs != _runs.end() ? Span<const Run>(runs->second) : Span<const Run> {};
      }

#pragma region Characters

      /// @brief Finds the addressable characters in @p box, which is in the `<textPath>` with index @p path.
      void FindCharacters(const ElementBox &box, size_t path) noexcept
      {
        const auto *element = DynamicDowncast<SVGElement>(_tree.GeneratingElement(box));
        if (const auto *textPath = element ? DynamicDowncast<SVGTextPathElement>(*element) : nullptr;
            textPath && !_isWrapped)
        {
          path = _paths.size();
          _paths.push_back(PathOf(*textPath));
        }
        auto span = _spans.size();
        _spans.push_back({&box, element, _characters.size(), 0});
        for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          if (const auto *textBox = DynamicDowncast<InlineTextBox>(*child))
          {
            FindCharactersIn(*textBox, path);
          }
          else
          {
            FindCharacters(Downcast<ElementBox>(*child), path);
          }
        }
        _spans[span].End = _characters.size();
      }

      void FindCharactersIn(const InlineTextBox &textBox, size_t path) noexcept
      {
        _textBoxes.push_back(&textBox);
        const auto &content = textBox.Content();
        auto keepsBreaks = css::computed::PreservesNewlines(textBox.Style().WhiteSpaceCollapse());
        auto clusters = text::TextBreakIterator {content, text::TextBreakUnit::GraphemeCluster};
        auto runs = RunsOf(textBox);
        auto run = runs.begin();
        for (size_t offset = 0; offset < content.size();)
        {
          while (run != runs.end() && offset >= ContentEndOf(FragmentOf(*run)))
          {
            ++run;
          }
          // White space that collapsed away isn't in any run.
          auto isInRun = run != runs.end() && offset >= FragmentOf(*run).TextStart;
          auto decoded = krys::text::DecodeUTF8(Span<const char8> {content}.subspan(offset));
          auto isLineBreak = !isInRun && keepsBreaks && decoded.CodePoint == U'\n';
          if (isLineBreak || (isInRun && !IsDiscardedSVGCharacter(decoded.CodePoint)))
          {
            auto line = isInRun ? run->Line : _characters.empty() ? 0 : LineAfter(_characters.back());
            _characters.push_back({.TextBox = &textBox,
                                   .Offset = offset,
                                   .Line = line,
                                   .Path = path,
                                   .StartsCluster = isLineBreak || offset == FragmentOf(*run).TextStart
                                                    || (!textBox.IsCombined()
                                                        && clusters.IsBoundary(static_cast<uint32>(offset))),
                                   .IsLineBreak = isLineBreak});
          }
          offset += decoded.Length;
        }
      }

      /// @brief The line that what comes right after @p character is on, if it's a line break.
      KRYS_NODISCARD static size_t LineAfter(const Character &character) noexcept
      {
        return character.IsLineBreak ? character.Line + 1 : character.Line;
      }

      /// @brief Reads where the `x`, `y`, `dx`, `dy` and `rotate` attributes put the characters. An element's
      /// override those of the elements it's in.
      /// @see https://svgwg.org/svg2-draft/text.html#TextElementXAttribute
      void ReadAttributes() noexcept
      {
        for (const auto &span : _spans)
        {
          const auto *element =
            span.Element ? DynamicDowncast<SVGTextPositioningElement>(*span.Element) : nullptr;
          // Text that wraps is only put where its first character is.
          auto count = _isWrapped ? static_cast<size_t>(span.Start == 0 && span.End) : span.End - span.Start;
          if (!element || !count)
          {
            continue;
          }
          auto lengths = svg::LengthContext(element, _viewport);
          auto forEach = [&](const SVGLengthList &list, auto &&set)
          {
            for (size_t i = 0; i < std::min(count, list.Items().size()); ++i)
            {
              set(_characters[span.Start + i], list.Items()[i]->Value().Value(lengths));
            }
          };
          // Vertical lines run down with their under side on the left, or up with it on the right.
          auto isHorizontal = _writingMode.IsHorizontal();
          auto xSign = isHorizontal || _writingMode.IsLineOverLeft() ? 1.f : -1.f;
          auto ySign = _writingMode.IsLineOverLeft() ? -1.f : 1.f;
          forEach(element->X(), [&](Character &character, float x)
                  { (isHorizontal ? character.Along : character.Under) = x * xSign; });
          forEach(element->Y(), [&](Character &character, float y)
                  { (isHorizontal ? character.Under : character.Along) = y * ySign; });
          if (_isWrapped)
          {
            continue;
          }
          forEach(element->Dx(), [&](Character &character, float dx)
                  { (isHorizontal ? character.AlongBy : character.UnderBy) = dx * xSign; });
          forEach(element->Dy(), [&](Character &character, float dy)
                  { (isHorizontal ? character.UnderBy : character.AlongBy) = dy * ySign; });
          if (const auto &angles = element->Rotate().Items(); !angles.empty())
          {
            // The last goes on for the rest.
            for (size_t i = 0; i < count; ++i)
            {
              _characters[span.Start + i].Angle = angles[std::min(i, angles.size() - 1)]->Value();
            }
          }
        }
      }

      /// @brief Finds the characters that start text chunks: those given places of their own, those that
      /// start a line, and the first ones on and after a path.
      /// @return Where they are, if any but lines' first ones do, for CSS to lay the chunks out apart.
      KRYS_NODISCARD TextChunkStarts FindChunkStarts() noexcept
      {
        TextChunkStarts starts;
        auto isNeeded = false;
        auto startsChunk = false;
        for (size_t i = 0; i < _characters.size(); ++i)
        {
          auto &character = _characters[i];
          const auto *previous = i ? &_characters[i - 1] : nullptr;
          auto startsLine = !previous || previous->Line != character.Line;
          // Text on a path is only put somewhere along it.
          startsChunk |= startsLine || previous->Path != character.Path || character.Along
                         || (character.Under && character.Path == NoSVGTextIndex);
          if (!character.StartsCluster)
          {
            // One in the middle of what's seen as a character isn't put anywhere, but the next starts a
            // chunk.
            continue;
          }
          character.StartsChunk = std::exchange(startsChunk, false);
          if (character.StartsChunk && !character.IsLineBreak)
          {
            isNeeded |= !startsLine;
            starts[character.TextBox].push_back(character.Offset);
          }
        }
        return isNeeded ? krys::move(starts) : TextChunkStarts {};
      }

      /// @brief The path @p element puts its text on, which is empty if it isn't rendered.
      /// @see https://svgwg.org/svg2-draft/text.html#TextPathElementHrefAttribute
      KRYS_NODISCARD SVGTextPath PathOf(const SVGTextPathElement &element) const noexcept
      {
        auto path = SVGTextPath {.IsReversed = element.Side() == svg::TextPathSide::Right};
        const SVGGeometryElement *shape = nullptr;
        if (const auto *data = element.PathAttribute())
        {
          path.Path = data->ToPath();
        }
        else
        {
          auto target = svg::TargetElement(element.Href(), element.TreeScopeForSVGReferences());
          const auto *targetElement = DynamicDowncast<SVGElement>(target.Element.get());
          shape = targetElement ? DynamicDowncast<SVGGeometryElement>(*targetElement) : nullptr;
          if (shape)
          {
            path.Path = PathOfShape(*shape);
          }
        }
        path.Length = path.Path.Length();
        const auto &offset = element.StartOffset();
        if (offset.IsPercentage())
        {
          path.StartOffset = offset.Fraction() * path.Length;
        }
        else
        {
          path.StartOffset = offset.Value(svg::LengthContext(&element, _viewport));
          if (shape)
          {
            path.StartOffset = shape->ScaleDistanceAlongPath(path.StartOffset, path.Length);
          }
        }
        auto verbs = path.Path.PaintPath().Verbs();
        path.IsLoop =
          path.Length > 0 && path.Path.IsClosed() && std::ranges::count(verbs, PathVerb::MoveTo) == 1;
        return path;
      }

      /// @brief @p shape's path, in the user space of a `<text>` that refers to it, as if the shape were in
      /// that.
      KRYS_NODISCARD Path PathOfShape(const SVGGeometryElement &shape) const noexcept
      {
        const auto *style = const_cast<SVGGeometryElement &>(shape).ComputedStyle();
        auto path = PathFromShape(shape, style, svg::LengthContext(&shape, _viewport));
        if (!style || path.IsEmpty())
        {
          return path;
        }
        auto isViewBox =
          css::computed::ToGeometryBox(style->TransformBox()) == css::computed::GeometryBox::ViewBox;
        auto data =
          TransformOperationData(isViewBox ? RectF({}, _viewport) : path.BoundingRect(), null, true);
        data.Zoom = style->UsedZoomForLength();
        path.Transform(shape.AnimatedLocalTransform(*style, data));
        return path;
      }

#pragma endregion

#pragma region Placement

      /// @brief Adds the typographic characters on the lines, where CSS puts them but for the attributes that
      /// shift them.
      /// @see https://svgwg.org/svg2-draft/text.html#TextLayoutAlgorithm
      void AddTypographicCharacters() noexcept
      {
        size_t next = 0;
        auto addLineBreaks = [&](const InlineTextBox *textBox, size_t end)
        {
          while (next < _characters.size() && _characters[next].TextBox == textBox
                 && _characters[next].Offset < end)
          {
            if (_characters[next].IsLineBreak)
            {
              auto last = !_placements.empty() && LineOf(_placements.back()) == _characters[next].Line
                            ? _placements.back().Along + _placements.back().Advance
                            : 0.f;
              _placements.push_back({.First = next, .Along = last});
            }
            ++next;
          }
        };
        auto lineStarts = LineStarts();
        for (const auto *textBox : _textBoxes)
        {
          for (const auto &run : RunsOf(*textBox))
          {
            const auto &fragment = FragmentOf(run);
            addLineBreaks(textBox, fragment.TextStart);
            auto isRightToLeft = fragment.Direction == krys::text::TextDirection::RTL;
            auto left = LeftOf(fragment) - lineStarts[run.Line];
            auto &textRun = _text->Runs.emplace_back(
              run.Line, run.Item, BoxIndexOf(textBox->Parent(), _text->Block.Lines[run.Line].IsFirst));
            for (const auto &character : TypographicCharactersOf(fragment))
            {
              auto first = next;
              // A hyphen after a line's last character isn't in the content.
              auto end = std::min(fragment.TextStart + character.End, ContentEndOf(fragment));
              while (next < _characters.size() && _characters[next].TextBox == textBox
                     && _characters[next].Offset < end)
              {
                ++next;
              }
              if (first == next)
              {
                // It goes with the one before it, as a discarded character does.
                if (!textRun.Characters.empty())
                {
                  auto &last = textRun.Characters.back();
                  last.End = character.End;
                  last.Left = std::min(last.Left, character.Left);
                  last.Width += character.Width;
                  _placements.back().Advance += (isRightToLeft ? -character.Width : character.Width) / _zoom;
                }
                continue;
              }
              auto start = left + character.Left + (isRightToLeft ? character.Width : 0.f);
              _placements.push_back(
                {.Run = _text->Runs.size() - 1,
                 .Index = textRun.Characters.size(),
                 .First = first,
                 .Along = start / _zoom,
                 .Advance = (isRightToLeft ? -character.Width : character.Width) / _zoom});
              textRun.Characters.push_back({.Start = character.Start,
                                            .End = character.End,
                                            .Left = character.Left,
                                            .Width = character.Width});
            }
          }
          addLineBreaks(textBox, NoSVGTextIndex);
        }

        // What shifts one that's in the middle of a typographic character shifts the next.
        auto shift = PointF {};
        size_t character = 0;
        for (auto &placement : _placements)
        {
          for (; character <= placement.First; ++character)
          {
            shift.Move(_characters[character].AlongBy, _characters[character].UnderBy);
          }
          placement.Along += shift.X();
          placement.Under += shift.Y();
        }
      }

      /// @brief Which of the text's boxes @p box is, with the style it has on or off the first line: added to
      /// them if it isn't one yet, after the ones it's in.
      KRYS_NODISCARD size_t BoxIndexOf(const ElementBox &box, bool isOnFirstLine) noexcept
      {
        auto &indices = _boxIndices[isOnFirstLine];
        if (auto it = indices.find(&box); it != indices.end())
        {
          return it->second;
        }
        auto parent = &box == &_block ? DecoratingBoxIndex(_fragment.GeneratingBox->Parent(), isOnFirstLine)
                                      : Maybe<size_t>(BoxIndexOf(box.Parent(), isOnFirstLine));
        return AddBox(box, isOnFirstLine, parent, box);
      }

      /// @brief Which of the text's boxes the nearest one to decorate it is, of @p box, which it's in, and
      /// those that's in, if one does.
      /// @see https://drafts.csswg.org/css-text-decor-4/#line-decoration
      KRYS_NODISCARD Maybe<size_t> DecoratingBoxIndex(const ElementBox &box, bool isOnFirstLine) noexcept
      {
        // An outermost `<svg>` is an atomic inline, which those around it don't decorate.
        const auto *element = DynamicDowncast<SVGElement>(_tree.GeneratingElement(box));
        auto isOutermost = element && element->IsOutermostSVGSVGElement();
        auto parent =
          box.HasParent() && !isOutermost ? DecoratingBoxIndex(box.Parent(), isOnFirstLine) : null;
        if (box.Style().TextDecorationLine().IsNone())
        {
          return parent;
        }
        return AddBox(box, isOnFirstLine, parent, _block);
      }

      /// @brief Adds @p box to the text's boxes, in the one that's @p parent, with its line decorations
      /// placed as those of @p lineBox are.
      /// @return Which of them it is.
      size_t AddBox(const ElementBox &box, bool isOnFirstLine, Maybe<size_t> parent,
                    const ElementBox &lineBox) noexcept
      {
        const auto &style = isOnFirstLine ? box.FirstLineStyle() : box.Style();
        auto index = _text->Boxes.size();
        _text->Boxes.push_back(
          {.Box = &box,
           .Style = &style,
           .FontStyle = isOnFirstLine ? &lineBox.FirstLineStyle() : &lineBox.Style(),
           .Parent = parent,
           .Baseline = SVGBaselineOffset(lineBox, isOnFirstLine) / _zoom,
           .Stroke = SVGStrokeOf(style, svg::LengthContext(&ElementOfText(), _viewport))});
        _boxIndices[isOnFirstLine].insert_or_assign(&box, index);
        return index;
      }

      KRYS_NODISCARD const SVGElement &ElementOfText() const noexcept
      {
        return Downcast<SVGElement>(*_tree.GeneratingElement(_block));
      }

      KRYS_NODISCARD static List<TypographicCharacter>
        TypographicCharactersOf(const InlineFragment &fragment) noexcept
      {
        auto run = fragment.Run();
        // What's combined upright is one.
        if (Downcast<InlineTextBox>(*fragment.GeneratingBox).IsCombined())
        {
          return {{0, run.Length(), 0.f, fragment.LineRight - fragment.LineLeft}};
        }
        auto characters = fragment.Style().GetFontCascade().TypographicCharacters(run);
        if (fragment.LeadingWordSpacing && !characters.empty())
        {
          characters.front().Left -= fragment.LeadingWordSpacing;
          characters.front().Width += fragment.LeadingWordSpacing;
        }
        return characters;
      }

      /// @brief Where @p fragment's text starts from the left of its line, in the units it's laid out in.
      KRYS_NODISCARD float LeftOf(const InlineFragment &fragment) const noexcept
      {
        return _writingMode.IsLineOverLeft() ? -fragment.LineRight : fragment.LineLeft;
      }

      /// @brief Where each line's content starts: its left, or its right if the text runs from right to left.
      KRYS_NODISCARD List<float> LineStarts() const noexcept
      {
        List<float> starts;
        for (const auto &line : _text->Block.Lines)
        {
          auto start = Maybe<float> {};
          for (const auto &item : line.Items)
          {
            if (!Is<InlineTextBox>(*item.GeneratingBox))
            {
              continue;
            }
            auto left = LeftOf(item) - item.LeadingWordSpacing;
            auto right = LeftOf(item) + (item.LineRight - item.LineLeft);
            start = _writingMode.IsBidiLTR() ? std::min(start.value_or(left), left)
                                             : std::max(start.value_or(right), right);
          }
          starts.push_back(start.value_or(0.f));
        }
        return starts;
      }

      KRYS_NODISCARD size_t LineOf(const Placement &placement) const noexcept
      {
        return _characters[placement.First].Line;
      }

      /// @brief How far below the first line's text position that of the line @p index is, in user units.
      KRYS_NODISCARD float LineOffset(size_t index) const noexcept
      {
        auto positionOf = [&](const LineFragment &line)
        {
          const auto &style = line.IsFirst ? _block.FirstLineStyle() : _block.Style();
          const auto &rect = line.RootInlineBoxRect;
          auto ascent = std::round(style.MetricsOfPrimaryFont().Ascent);
          auto alphabetic = rect.Y().ToFloat() + ascent;
          if (_writingMode.IsVerticalTypographic())
          {
            // It's centred on the central baseline.
            const auto &metrics = style.MetricsOfPrimaryFont();
            alphabetic =
              -(rect.X().ToFloat() + rect.Width().ToFloat() / 2) + (metrics.Ascent - metrics.Descent) / 2;
          }
          else if (_writingMode.IsVertical())
          {
            alphabetic =
              _writingMode.IsLineOverLeft() ? rect.X().ToFloat() + ascent : -rect.MaxX().ToFloat() + ascent;
          }
          return alphabetic - SVGBaselineOffset(_block, line.IsFirst);
        };
        const auto &lines = _text->Block.Lines;
        return index && index < lines.size() ? (positionOf(lines[index]) - positionOf(lines.front())) / _zoom
                                             : 0.f;
      }

      /// @brief Spreads out or stretches what's in the element with index @p index to its `textLength`.
      /// @see https://svgwg.org/svg2-draft/text.html#TextElementTextLengthAttribute
      void ApplyTextLength(size_t index) noexcept
      {
        const auto &span = _spans[index];
        const auto *element = span.Element ? DynamicDowncast<SVGTextContentElement>(*span.Element) : nullptr;
        auto length = element ? element->TextLength(svg::LengthContext(element, _viewport)) : null;
        if (!length)
        {
          return;
        }
        auto begin = std::ranges::lower_bound(_placements, span.Start, {}, &Placement::First);
        auto end = std::ranges::lower_bound(_placements, span.End, {}, &Placement::First);
        if (begin == end
            || std::any_of(begin, end,
                           [](const Placement &placement) { return placement.Run == NoSVGTextIndex; }))
        {
          return;
        }
        auto [left, right] = EdgesOf(begin, end);
        auto isLeftToRight = span.Box->Style().GetWritingMode().IsBidiLTR();
        auto growth = *length - (right - left);
        if (element->LengthAdjust() == svg::LengthAdjust::SpacingAndGlyphs)
        {
          if (right <= left)
          {
            return;
          }
          auto scale = *length / (right - left);
          auto origin = isLeftToRight ? left : right;
          for (auto placement = begin; placement != end; ++placement)
          {
            placement->Along = origin + (placement->Along - origin) * scale;
            placement->Advance *= scale;
            CharacterOf(*placement).Stretch *= scale;
          }
        }
        else if (!SpaceOut(begin, end, growth, isLeftToRight))
        {
          return;
        }
        for (auto placement = begin; placement != end; ++placement)
        {
          placement->AdjustedSpan = index;
        }
        // What comes after it on its line makes room.
        for (auto placement = _placements.begin(); placement != _placements.end(); ++placement)
        {
          if ((placement >= begin && placement < end) || LineOf(*placement) != LineOf(*begin))
          {
            continue;
          }
          constexpr auto tolerance = 1.f / 64;
          if (isLeftToRight && placement->Left() >= right - tolerance)
          {
            placement->Along += growth;
          }
          else if (!isLeftToRight && placement->Right() <= left + tolerance)
          {
            placement->Along -= growth;
          }
        }
      }

      /// @brief Moves the typographic characters from @p begin to @p end apart, so that together they take
      /// @p growth more: each on its own, but those of an element already adjusted together.
      /// @return Whether there's more than one to move.
      KRYS_NODISCARD bool SpaceOut(List<Placement>::iterator begin, List<Placement>::iterator end,
                                   float growth, bool isLeftToRight) noexcept
      {
        struct Unit
        {
          float Edge;
          List<Placement *> Placements;
        };

        List<Unit> units;
        for (auto placement = begin; placement != end; ++placement)
        {
          auto edge = isLeftToRight ? placement->Left() : -placement->Right();
          if (placement->AdjustedSpan != NoSVGTextIndex && placement != begin
              && std::prev(placement)->AdjustedSpan == placement->AdjustedSpan)
          {
            units.back().Edge = std::min(units.back().Edge, edge);
            units.back().Placements.push_back(&*placement);
            continue;
          }
          units.push_back({edge, {&*placement}});
        }
        if (units.size() < 2)
        {
          return false;
        }
        // In the order they're seen in, whichever way each runs.
        std::ranges::stable_sort(units, {}, &Unit::Edge);
        auto gap = growth / static_cast<float>(units.size() - 1);
        for (size_t i = 0; i < units.size(); ++i)
        {
          for (auto *placement : units[i].Placements)
          {
            placement->Along += (isLeftToRight ? gap : -gap) * static_cast<float>(i);
          }
        }
        return true;
      }

      KRYS_NODISCARD SVGTextCharacter &CharacterOf(const Placement &placement) noexcept
      {
        return _text->Runs[placement.Run].Characters[placement.Index];
      }

      /// @brief How long the lines of wrapped text can be, in user units.
      KRYS_NODISCARD float WrappingLength() const noexcept
      {
        const auto &box = _text->Block.BorderBoxRect;
        return (_writingMode.IsHorizontal() ? box.Width() : box.Height()).ToFloat() / _zoom;
      }

      /// @brief Clips the lines of wrapped text that are too long, or ends them with an ellipsis, as the
      /// `<text>`'s `text-overflow` says.
      /// @see https://svgwg.org/svg2-draft/text.html#TextOverflowProperty
      void ApplyTextOverflow() noexcept
      {
        for (size_t begin = 0; begin < _placements.size();)
        {
          auto line = LineOf(_placements[begin]);
          auto end = begin;
          // Those that can be seen, from the edge the line starts at.
          List<size_t> shown;
          for (; end < _placements.size() && LineOf(_placements[end]) == line; ++end)
          {
            const auto &placement = _placements[end];
            if (placement.Run != NoSVGTextIndex && !IsSpace(placement))
            {
              shown.push_back(end);
            }
          }
          std::ranges::stable_sort(shown, {}, [&](size_t index) { return EndAlongLine(_placements[index]); });
          begin = end;
          if (shown.empty() || EndAlongLine(_placements[shown.back()]) <= WrappingLength() + 1 / 64.f)
          {
            continue;
          }
          if (_fragment.GeneratingBox->Style().TextOverflow() == css::computed::TextOverflow::Clip)
          {
            ClipLine(line);
            continue;
          }
          EndWithEllipsis(shown, end);
          ++begin;
        }
      }

      KRYS_NODISCARD bool IsSpace(const Placement &placement) const noexcept
      {
        const auto &character = _characters[placement.First];
        return krys::text::IsASCIIWhitespace(character.TextBox->Content()[character.Offset]);
      }

      /// @brief How far from where its line starts @p placement ends.
      KRYS_NODISCARD float EndAlongLine(const Placement &placement) const noexcept
      {
        return _writingMode.IsBidiLTR() ? placement.Right() : -placement.Left();
      }

      /// @brief Has the runs on the line @p index clipped, to where they're told once it's placed.
      void ClipLine(size_t index) noexcept
      {
        for (auto &run : _text->Runs)
        {
          if (run.Line == index)
          {
            run.Clip = RectF {};
          }
        }
      }

      /// @brief Has an ellipsis in place of the last of the @p shown placements on a line, as many as it
      /// takes for it to fit, but for the first of them. It's styled as the first that it's in place of.
      /// @param end The index of the first placement after those of the line, where the ellipsis's goes.
      void EndWithEllipsis(Span<const size_t> shown, size_t end) noexcept
      {
        auto cached = shown.size();
        auto width = 0.f;
        auto fits = false;
        while (cached > 1 && !fits)
        {
          --cached;
          const auto &run = _text->Runs[_placements[shown[cached]].Run];
          width = _text->FragmentOf(run).Style().GetFontCascade().Width(Ellipsis) / _zoom;
          fits = EndAlongLine(_placements[shown[cached - 1]]) + width <= WrappingLength() + 1 / 64.f;
        }
        if (!fits)
        {
          ClipLine(LineOf(_placements[shown.front()]));
        }
        if (cached == shown.size())
        {
          return;
        }
        auto edge = EndAlongLine(_placements[shown[cached - 1]]);
        for (auto index = end;
             index-- > 0 && LineOf(_placements[index]) == LineOf(_placements[shown.front()]);)
        {
          if (_placements[index].Run != NoSVGTextIndex && EndAlongLine(_placements[index]) > edge)
          {
            CharacterOf(_placements[index]).IsTruncated = true;
          }
        }

        const auto &replaced = _placements[shown[cached]];
        auto &run = _text->Runs[replaced.Run];
        auto &fragment = _text->Block.Lines[run.Line].Items[run.Item];
        auto shownText = utf8_string(fragment.RenderedText());
        const auto start = shownText.size();
        shownText += Ellipsis;
        fragment.ShowText(shownText);
        auto drawn = fragment.Style().GetFontCascade().TypographicCharacters(fragment.Run()).back();
        run.Characters.push_back({.Start = static_cast<uint32>(start),
                                  .End = static_cast<uint32>(shownText.size()),
                                  .Left = drawn.Left,
                                  .Width = drawn.Width,
                                  .IsEllipsis = true});
        auto isRightToLeft = fragment.Direction == krys::text::TextDirection::RTL;
        auto left = _writingMode.IsBidiLTR() ? edge : -edge - width;
        auto placement = Placement {.Run = replaced.Run,
                                    .Index = run.Characters.size() - 1,
                                    .First = _placements[end - 1].First,
                                    .Along = isRightToLeft ? left + width : left,
                                    .Under = replaced.Under,
                                    .Advance = isRightToLeft ? -width : width};
        _placements.insert(_placements.begin() + static_cast<std::ptrdiff_t>(end), placement);
      }

      /// @brief Puts each chunk where its attributes say, or after what's before it, and aligns it there as
      /// its `text-anchor` says.
      /// @see https://svgwg.org/svg2-draft/text.html#TextAnchoringProperties
      void PlaceChunks() noexcept
      {
        // How far chunks are from where they would be, but for how each is aligned, and those on a path from
        // where they would be along it.
        auto shift = PointF {};
        auto pathShift = PointF {};
        auto lineStart = PointF {};
        auto lineStartOffset = 0.f;
        // Where a path's text would start if it weren't on one.
        auto pathStart = PointF {};
        const Character *previous = nullptr;
        uint32 chunk = 0;
        for (auto begin = _placements.begin(); begin != _placements.end(); ++chunk)
        {
          auto end = std::find_if(std::next(begin), _placements.end(), [&](const Placement &placement)
                                  { return _characters[placement.First].StartsChunk; });
          auto [left, right] = EdgesOf(begin, end);
          // It starts where its first character does, or if that runs the other way from the line, at the
          // edge that the line runs from.
          auto isLineLeftToRight = _writingMode.IsBidiLTR();
          auto isTurnedBack = isLineLeftToRight ? begin->Advance < 0 : begin->Advance > 0;
          auto start = PointF(!isTurnedBack ? begin->Along : isLineLeftToRight ? left : right, begin->Under);
          const auto &character = _characters[begin->First];
          auto by = PointF(character.AlongBy, character.UnderBy);
          auto isOnPath = character.Path != NoSVGTextIndex;
          auto along = character.Along;
          auto under = isOnPath ? Maybe<float> {} : character.Under;
          auto startsLine = !previous || previous->Line != character.Line;
          auto goesOnFromPath =
            !startsLine && previous->Path != NoSVGTextIndex && !isOnPath && !along && !under;
          if (goesOnFromPath)
          {
            // It starts at the end of the path, whatever shifts it.
            const auto &path = _paths[previous->Path];
            auto pathEnd = path.Path.IsEmpty() ? pathStart : SVGPointToLine(path.End(), _writingMode);
            along = pathEnd.X();
            under = pathEnd.Y();
            by = {};
          }
          else if (startsLine)
          {
            // It starts under the start of the line before it.
            auto offset = LineOffset(character.Line);
            along = along.value_or(lineStart.X());
            under = under.value_or(lineStart.Y() + offset - lineStartOffset);
            lineStartOffset = offset;
          }
          if (along)
          {
            shift.SetX(*along + by.X() - start.X());
          }
          if (under)
          {
            shift.SetY(*under + by.Y() - start.Y());
          }
          if (isOnPath)
          {
            if (!previous || previous->Path != character.Path)
            {
              pathStart = PointF(start.X() + shift.X(),
                                 character.Under ? *character.Under + by.Y() : start.Y() + shift.Y());
              pathShift = PointF(by.X() - start.X(), by.Y() - start.Y());
            }
            if (character.Along)
            {
              pathShift.SetX(shift.X());
            }
          }
          if (startsLine)
          {
            lineStart = isOnPath ? pathStart : start + shift;
          }

          auto alignment = 0.f;
          if (!goesOnFromPath)
          {
            const auto &style = character.TextBox->Style();
            auto isLeftAligned =
              (style.TextAnchor() == css::computed::TextAnchor::Start) == style.GetWritingMode().IsBidiLTR();
            auto aligned = style.TextAnchor() == css::computed::TextAnchor::Middle ? (left + right) / 2
                           : isLeftAligned                                         ? left
                                                                                   : right;
            alignment = start.X() - aligned;
          }
          auto chunkShift = isOnPath ? pathShift : shift;
          for (auto placement = begin; placement != end; ++placement)
          {
            placement->Along += chunkShift.X() + alignment;
            placement->Under += chunkShift.Y();
            if (placement->Run != NoSVGTextIndex)
            {
              CharacterOf(*placement).Chunk = chunk;
              if (auto &clip = _text->Runs[placement->Run].Clip)
              {
                clip = WrappingAreaAt(start.X() + shift.X(), character.TextBox->Style());
              }
            }
          }
          previous = &_characters[std::prev(end)->First];
          begin = end;
        }
      }

      /// @brief What a line of text styled @p style that's aligned at @p along can be painted in: as long as
      /// that, and as high as it likes.
      KRYS_NODISCARD RectF WrappingAreaAt(float along, const css::ComputedStyle &style) const noexcept
      {
        constexpr auto reach = 1e5f;
        auto length = WrappingLength();
        auto isLeftAligned =
          (style.TextAnchor() == css::computed::TextAnchor::Start) == style.GetWritingMode().IsBidiLTR();
        auto left = style.TextAnchor() == css::computed::TextAnchor::Middle ? along - length / 2
                    : isLeftAligned                                         ? along
                                                                            : along - length;
        auto area = RectF(SVGPointFromLine(PointF(left, -reach), _writingMode), SizeF());
        area.UniteEvenIfEmpty(RectF(SVGPointFromLine(PointF(left + length, reach), _writingMode), SizeF()));
        return area;
      }

      /// @brief The left and right edges of the typographic characters from @p begin to @p end together, but
      /// for those an ellipsis is in place of.
      KRYS_NODISCARD Pair<float, float> EdgesOf(List<Placement>::const_iterator begin,
                                                List<Placement>::const_iterator end) const noexcept
      {
        auto left = std::numeric_limits<float>::infinity();
        auto right = -left;
        for (auto placement = begin; placement != end; ++placement)
        {
          if (placement->Run != NoSVGTextIndex
              && _text->Runs[placement->Run].Characters[placement->Index].IsTruncated)
          {
            continue;
          }
          left = std::min(left, placement->Left());
          right = std::max(right, placement->Right());
        }
        return {left, right};
      }

      /// @brief Takes the typographic characters to user space, those on paths by way of those.
      void PlaceCharacters() noexcept
      {
        for (const auto &placement : _placements)
        {
          if (placement.Run == NoSVGTextIndex)
          {
            continue;
          }
          const auto &first = _characters[placement.First];
          auto &character = CharacterOf(placement);
          character.Angle = first.Angle;
          if (first.Path == NoSVGTextIndex)
          {
            character.Position = SVGPointFromLine(PointF(placement.Along, placement.Under), _writingMode);
            continue;
          }
          const auto &path = _paths[first.Path];
          auto middle = placement.Along + placement.Advance / 2;
          if (!IsOnPath(path, middle, first.TextBox->Style()))
          {
            character.IsHidden = true;
            continue;
          }
          middle += path.StartOffset;
          if (path.IsLoop)
          {
            middle = std::fmod(std::fmod(middle, path.Length) + path.Length, path.Length);
          }
          // Its middle is on the path, and it's turned to follow it there.
          auto [point, angle] = path.At(middle);
          auto radians = angle * std::numbers::pi_v<float> / 180;
          auto along = SizeF(std::cos(radians), std::sin(radians));
          auto back = placement.Advance / 2;
          character.Position = PointF(point.X() - along.Width() * back - along.Height() * placement.Under,
                                      point.Y() - along.Height() * back + along.Width() * placement.Under);
          character.Angle += angle - SVGLineAngle(_writingMode);
        }
      }

      /// @brief Whether @p middle, a distance from the start offset of @p path, is on it, for text styled
      /// @p style. Text goes once around a loop, from the start offset or to it, or half way either side.
      /// @see https://svgwg.org/svg2-draft/text.html#TextPathElementStartOffsetAttribute
      KRYS_NODISCARD static bool IsOnPath(const SVGTextPath &path, float middle,
                                          const css::ComputedStyle &style) noexcept
      {
        if (path.Path.IsEmpty())
        {
          return false;
        }
        if (!path.IsLoop)
        {
          return middle + path.StartOffset >= 0 && middle + path.StartOffset <= path.Length;
        }
        if (style.TextAnchor() == css::computed::TextAnchor::Middle)
        {
          return std::abs(middle) <= path.Length / 2;
        }
        auto goesForwards =
          (style.TextAnchor() == css::computed::TextAnchor::Start) == style.GetWritingMode().IsBidiLTR();
        return goesForwards ? middle >= 0 && middle <= path.Length : middle <= 0 && middle >= -path.Length;
      }

#pragma endregion

      /// @brief Gives the elements in the text fragments of their own, and them and the text their bounds:
      /// the cells of the glyphs in them.
      /// @see https://svgwg.org/svg2-draft/coords.html#BoundingBoxes
      void AddBounds() noexcept
      {
        HashMap<const Box *, RectF> bounds;
        for (const auto &run : _text->Runs)
        {
          for (const auto &character : run.Characters)
          {
            auto cell = _text->CellOf(run, character);
            // An ellipsis changes nothing but what's painted.
            if (character.IsHidden || character.IsEllipsis || cell.IsNaN())
            {
              continue;
            }
            for (const auto *box = &_text->FragmentOf(run).GeneratingBox->Parent();; box = &box->Parent())
            {
              if (auto [entry, isNew] = bounds.try_emplace(box, cell); !isNew)
              {
                entry->second.UniteEvenIfEmpty(cell);
              }
              if (box == &_block)
              {
                break;
              }
            }
          }
        }
        size_t run = 0;
        AddElements(_fragment, _block, bounds, run);
        _text->ObjectBoundingBox = _fragment.ObjectBoundingBox;
      }

      /// @brief Gives @p fragment, the text's or that of an element in it, what's in its @p box, whose text
      /// starts with the text's run @p run.
      /// @param[in,out] run The one after the last in it, once it's done.
      void AddElements(SVGFragment &fragment, const ElementBox &box,
                       const HashMap<const Box *, RectF> &bounds, size_t &run) const noexcept
      {
        if (auto it = bounds.find(&box); it != bounds.end())
        {
          fragment.ObjectBoundingBox = it->second;
        }
        fragment.TextPart = {.Text = _text.get(), .FirstRun = run};
        AddElementsIn(fragment, box, bounds, run);
        fragment.TextPart.EndRun = run;
      }

      void AddElementsIn(SVGFragment &fragment, const ElementBox &box,
                         const HashMap<const Box *, RectF> &bounds, size_t &run) const noexcept
      {
        for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          if (const auto *textBox = DynamicDowncast<InlineTextBox>(*child))
          {
            run += RunsOf(*textBox).size();
            continue;
          }
          const auto &childBox = Downcast<ElementBox>(*child);
          if (!_tree.GeneratingElement(childBox))
          {
            // What's in a box of no element, such as a first letter's, is its parent's.
            AddElementsIn(fragment, childBox, bounds, run);
            continue;
          }
          SVGFragment element;
          element.GeneratingBox = ShareCheckedPtr(&childBox);
          element.Type = SVGFragmentType::TextSpan;
          element.NearestViewport = _viewport;
          AddElements(element, childBox, bounds, run);
          fragment.Children.push_back(krys::move(element));
        }
      }
    };
  }

  void LayOutSVGText(SVGFragment &fragment, const BoxTree &tree, SizeF viewport) noexcept
  {
    SVGTextLayout(fragment, tree, viewport).LayOut();
  }
}
