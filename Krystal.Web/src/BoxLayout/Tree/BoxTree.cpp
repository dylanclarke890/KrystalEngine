#include "Krystal.Web/BoxLayout/Tree/BoxTree.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Web/BoxLayout/Block/CachedLayout.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"

#include "Krystal.Core/Strings/CodePointIterator.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"
#include "Krystal.Core/Utils/SetForScope.hpp"
#include "Krystal.Text/Bidi.hpp"
#include "Krystal.Text/CharacterProperties.hpp"
#include "Krystal.Text/TextBreakIterator.hpp"
#include "Krystal.Web/BoxLayout/FormControls/FileInputLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/ListBoxLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/MenuListLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/SliderLayout.hpp"
#include "Krystal.Web/BoxLayout/FormControls/TextControlLayout.hpp"
#include "Krystal.Web/BoxLayout/Grid/GridTrackSizer.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/TextTransform.hpp"
#include "Krystal.Web/BoxLayout/Inline/Text/TextUtil.hpp"
#include "Krystal.Web/BoxLayout/Math/MathLayout.hpp"
#include "Krystal.Web/BoxLayout/SVG/SVGLayout.hpp"
#include "Krystal.Web/BoxLayout/Tree/AnonymousStyle.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutElementBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInitialContainingBlock.hpp"
#include "Krystal.Web/BoxLayout/Tree/LayoutInlineTextBox.hpp"
#include "Krystal.Web/BoxLayout/Tree/QuoteText.hpp"
#include "Krystal.Web/BoxLayout/Tree/SVGTextBoxes.hpp"
#include "Krystal.Web/CSS/Backgrounds/FillLayers.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle.hpp"
#include "Krystal.Web/CSS/Cascade/Inheritance.hpp"
#include "Krystal.Web/CSS/Contain/Used/Containment.hpp"
#include "Krystal.Web/CSS/Content/Computed/Content.hpp"
#include "Krystal.Web/CSS/Content/Computed/ContentQueries.hpp"
#include "Krystal.Web/CSS/CounterStyles/CounterStyle.hpp"
#include "Krystal.Web/CSS/CounterStyles/TreeScopedCounterStyles.hpp"
#include "Krystal.Web/CSS/FilterEffects/Computed/Filter.hpp"
#include "Krystal.Web/CSS/Images/Computed/ImageOrientation.hpp"
#include "Krystal.Web/CSS/Images/StyleImage.hpp"
#include "Krystal.Web/CSS/Lists/Computed/Counters.hpp"
#include "Krystal.Web/CSS/Lists/Computed/ListStyleType.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementIdentifier.hpp"
#include "Krystal.Web/CSS/Pseudo/PseudoElementRequest.hpp"
#include "Krystal.Web/CSS/Resolution/PendingResources.hpp"
#include "Krystal.Web/CSS/Resolution/ResolvedStyle.hpp"
#include "Krystal.Web/CSS/Resolution/StyleResolver.hpp"
#include "Krystal.Web/CSS/Transforms/Computed/TransformsQueries.hpp"
#include "Krystal.Web/CSS/Transforms/Used/TransformStyle.hpp"
#include "Krystal.Web/DOM/Internals/Iterators/ComposedTreeIterator.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/PseudoElement.hpp"
#include "Krystal.Web/DOM/Nodes/Text.hpp"
#include "Krystal.Web/Graphics/Fonts/Cascade/FontCascadeCharacters.hpp"
#include "Krystal.Web/Graphics/Images/Image.hpp"
#include "Krystal.Web/HTML/Elements/HTMLAnchorElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBodyElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLBRElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLButtonElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLCanvasElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLFieldSetElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLImageElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLLegendElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLMenuElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOListElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLOptionElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLSelectElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLTextAreaElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLUListElement.hpp"
#include "Krystal.Web/HTML/Elements/HTMLWBRElement.hpp"
#include "Krystal.Web/HTML/Forms/ShadowControlParts/TextControlInnerElements.hpp"
#include "Krystal.Web/HTML/Images/HTMLImageLoader.hpp"
#include "Krystal.Web/Loader/Cache/CachedImage.hpp"
#include "Krystal.Web/MathML/Elements/MathMLElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGForeignObjectElement.hpp"
#include "Krystal.Web/SVG/Elements/SVGSvgElement.hpp"
#include "Krystal.Web/SVG/Graphics/SVGImage.hpp"
#include "Krystal.Web/SVG/LengthContext.hpp"
#include <algorithm>

namespace krys::web::layout
{
  namespace
  {
    KRYS_NODISCARD Box::NodeType BoxTreeNodeType(const Document &document, const Element &element) noexcept
    {
      if (&element == document.DocumentElement().get())
      {
        return Box::NodeType::DocumentElement;
      }
      if (&element == document.Body().get())
      {
        return Box::NodeType::Body;
      }
      if (auto *htmlElement = DynamicDowncast<HTMLElement>(element))
      {
        if (Is<HTMLBRElement>(*htmlElement))
        {
          return Box::NodeType::LineBreak;
        }
        if (Is<HTMLWBRElement>(*htmlElement))
        {
          return Box::NodeType::WordBreakOpportunity;
        }
        if (Is<HTMLAnchorElement>(*htmlElement))
        {
          return Box::NodeType::Anchor;
        }
        if (htmlElement->TagQualifiedName().TagName() == TagName::font)
        {
          return Box::NodeType::Font;
        }
      }
      return Box::NodeType::GenericElement;
    }

    /// @brief Whether @p element, whose display is @p display, is laid out as a button: its content in a
    /// block of its own, centred in it. A `button` that's a flex or grid container lays its content out as
    /// one.
    /// @see https://html.spec.whatwg.org/multipage/rendering.html#button-layout
    KRYS_NODISCARD bool HasButtonLayout(const Element &element, css::computed::Display display) noexcept
    {
      const auto *htmlElement = DynamicDowncast<HTMLElement>(element);
      if (!htmlElement)
      {
        return false;
      }
      if (const auto *input = DynamicDowncast<HTMLInputElement>(*htmlElement))
      {
        return input->IsTextButton();
      }
      return Is<HTMLButtonElement>(*htmlElement) && !css::computed::IsFlexOrGridContainer(display);
    }

    /// @brief Whether @p text is all white space, whether or not that collapses.
    KRYS_NODISCARD bool IsOnlyWhiteSpace(utf8_stringview text) noexcept
    {
      return std::ranges::all_of(text,
                                 [](char8_t character)
                                 {
                                   return character == u8' ' || character == u8'\t' || character == u8'\n'
                                          || character == u8'\r' || character == u8'\f';
                                 });
    }

    /// @brief Whether @p text is all white space that @p style collapses away next to block-level boxes.
    KRYS_NODISCARD bool IsCollapsibleWhiteSpace(utf8_stringview text,
                                                const css::ComputedStyle &style) noexcept
    {
      return css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()) && IsOnlyWhiteSpace(text);
    }

    /// @brief The parts of a table's structure a box can be, other than the table.
    enum class BoxTreeTablePart : uint8
    {
      None,
      RowGroup,
      Row,
      Cell,
      Caption,
      ColumnGroup,
      Column,
    };

    KRYS_NODISCARD BoxTreeTablePart TablePartOf(const Box &box) noexcept
    {
      switch (box.Style().Display())
      {
        case css::computed::Display::TableRowGroup:
        case css::computed::Display::TableHeaderGroup:
        case css::computed::Display::TableFooterGroup: return BoxTreeTablePart::RowGroup;
        case css::computed::Display::TableRow:         return BoxTreeTablePart::Row;
        case css::computed::Display::TableCell:        return BoxTreeTablePart::Cell;
        case css::computed::Display::TableCaption:     return BoxTreeTablePart::Caption;
        case css::computed::Display::TableColumnGroup: return BoxTreeTablePart::ColumnGroup;
        case css::computed::Display::TableColumn:      return BoxTreeTablePart::Column;
        default:                                       return BoxTreeTablePart::None;
      }
    }

    /// @brief Whether @p box is text that's all collapsible white space.
    KRYS_NODISCARD bool IsCollapsibleWhiteSpaceBox(const Box &box) noexcept
    {
      auto *text = DynamicDowncast<InlineTextBox>(box);
      return text && IsCollapsibleWhiteSpace(text->Content(), text->Style());
    }

    KRYS_NODISCARD EnumSet<InlineTextBox::ContentCharacteristic>
      TextContentCharacteristics(utf8_stringview text, const css::ComputedStyle &style) noexcept
    {
      using ContentCharacteristic = InlineTextBox::ContentCharacteristic;
      auto characteristics = EnumSet<ContentCharacteristic> {};
      auto codePath = CharacterRangeCodePath(text);
      auto canUseSimpleFontCodePath = codePath == TextCodePath::Simple;
      if (canUseSimpleFontCodePath)
      {
        characteristics.Add(ContentCharacteristic::CanUseSimpleFontCodepath);
      }
      if (codePath == TextCodePath::SimpleWithGlyphOverflow)
      {
        characteristics.Add(ContentCharacteristic::ShouldUseSimpleGlyphOverflowCodePath);
      }
      if (canUseSimpleFontCodePath
          && TextUtil::CanUseSimplifiedTextMeasuring(
            text, style.GetFontCascade(), css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()),
            nullptr))
      {
        characteristics.Add(ContentCharacteristic::CanUseSimplifiedContentMeasuring);
      }
      if (TextUtil::HasPositionDependentContentWidth(text))
      {
        characteristics.Add(ContentCharacteristic::HasPositionDependentContentWidth);
      }
      if (TextUtil::ContainsStrongDirectionalityText(text))
      {
        characteristics.Add(ContentCharacteristic::HasStrongDirectionalityContent);
      }
      return characteristics;
    }

    /// @brief The element whose list a list item @p item is in: the nearest `ol`, `ul` or `menu` ancestor, or
    /// one with style containment, which scopes counters, or else its parent.
    /// @see https://html.spec.whatwg.org/multipage/grouping-content.html#list-owner
    /// @see https://drafts.csswg.org/css-contain-2/#containment-style
    KRYS_NODISCARD Element *BoxTreeListOwner(const Element &item) noexcept
    {
      const auto *pseudoElement = DynamicDowncast<PseudoElement>(item);
      auto *parent = pseudoElement ? pseudoElement->HostElement() : item.ParentElement();
      for (auto *ancestor = parent; ancestor; ancestor = ancestor->ParentElement())
      {
        if (auto *htmlElement = DynamicDowncast<HTMLElement>(*ancestor);
            htmlElement
            && (Is<HTMLOListElement>(*htmlElement) || Is<HTMLUListElement>(*htmlElement)
                || Is<HTMLMenuElement>(*htmlElement)))
        {
          return ancestor;
        }
        // Its style applies once it generates a box.
        if (const auto *style = ancestor->ExistingComputedStyle();
            style && style->Display() != css::computed::Display::None
            && css::used::ShouldApplyStyleContainment(*style, *ancestor))
        {
          return ancestor;
        }
      }
      return parent;
    }

    /// @brief Where a list item's marker goes: in the first block container under @p block, in tree order
    /// through in-flow block boxes, that holds a line, or else in the first empty one, as the render tree
    /// puts it.
    /// @return The block container holding the first line, and the empty one to fall back to.
    KRYS_NODISCARD std::pair<ElementBox *, ElementBox *> BoxTreeMarkerParent(ElementBox &block) noexcept
    {
      ElementBox *fallback = nullptr;
      for (auto *child = block.FirstChild(); child; child = child->NextSibling())
      {
        if (!child->IsBlockLevelBox())
        {
          return {&block, nullptr};
        }
        auto *childBox = DynamicDowncast<ElementBox>(*child);
        if (!child->IsInFlow() || !childBox)
        {
          continue;
        }
        if (childBox->IsReplacedBox())
        {
          break;
        }
        auto [parent, nestedFallback] = BoxTreeMarkerParent(*childBox);
        if (parent)
        {
          return {parent, nullptr};
        }
        if (!fallback)
        {
          fallback = nestedFallback ? nestedFallback : !childBox->FirstInFlowChild() ? childBox : nullptr;
        }
      }
      return {nullptr, fallback};
    }

    /// @brief Whether @p c is punctuation that goes with a first letter, before or after it: open, close,
    /// initial, final or other punctuation.
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-letter-pattern
    KRYS_NODISCARD bool IsBoxTreeFirstLetterPunctuation(char32 c) noexcept
    {
      return text::IsInGeneralCategory(c, text::GeneralCategorySet {text::GeneralCategory::OpenPunctuation,
                                                                    text::GeneralCategory::ClosePunctuation,
                                                                    text::GeneralCategory::InitialPunctuation,
                                                                    text::GeneralCategory::FinalPunctuation,
                                                                    text::GeneralCategory::OtherPunctuation});
    }

    /// @brief How many code units of @p text its first letter takes, with the spaces and punctuation before
    /// it and the punctuation after it (and the spaces between), as the render tree takes them: none if it's
    /// empty.
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-letter-pattern
    KRYS_NODISCARD size_t BoxTreeFirstLetterLength(utf8_stringview text) noexcept
    {
      auto codePointAt = [&](size_t offset)
      {
        return *text::CodePointIterator(text.substr(offset));
      };
      auto graphemeEnd = [&](size_t offset)
      {
        return offset + text::NumCodeUnitsInGraphemeClusters(text.substr(offset), 1);
      };
      auto goesAround = [](char32 c)
      {
        return c == ' ' || c == '\n' || c == '\t' || c == '\r' || c == '\f' || c == text::NoBreakSpace
               || IsBoxTreeFirstLetterPunctuation(c);
      };
      auto length = size_t {0};
      while (length < text.size() && goesAround(codePointAt(length)))
      {
        length = graphemeEnd(length);
      }
      if (length < text.size())
      {
        length = graphemeEnd(length);
      }
      // Punctuation after it joins it, past spaces, but spaces alone don't.
      for (auto offset = length; offset < text.size();)
      {
        auto c = codePointAt(offset);
        if (!goesAround(c))
        {
          break;
        }
        offset = graphemeEnd(offset);
        if (IsBoxTreeFirstLetterPunctuation(c))
        {
          length = offset;
        }
      }
      return length;
    }

    /// @brief The style of the box holding a first letter, from its `::first-letter` style @p pseudoStyle in
    /// the block container with @p blockStyle: inline, or a block if it floats (as an initial letter that
    /// drops does, to the start of the line), never positioned, and as an initial letter, in the font size
    /// whose cap height spans its lines. In a `<text>` (@p isSVGText), it's only ever inline.
    /// @see https://drafts.csswg.org/css-inline-3/#sizing-initial-letter
    KRYS_NODISCARD css::ComputedStyle BoxTreeFirstLetterStyle(const css::ComputedStyle &pseudoStyle,
                                                              const css::ComputedStyle &blockStyle,
                                                              bool isSVGText) noexcept
    {
      auto style = css::ComputedStyle::Clone(pseudoStyle);
      if (isSVGText)
      {
        style.SetFloating(css::computed::Float::None);
        style.SetInitialLetter(css::computed::InitialInitialLetter());
      }
      auto initialLetter = style.InitialLetter();
      if (initialLetter.Drop() >= 1 && style.UsedFloat() == css::computed::Float::None)
      {
        style.SetFloating(style.GetWritingMode().IsBidiLTR() ? css::computed::Float::Left
                                                             : css::computed::Float::Right);
      }
      if (initialLetter.Height() >= 1 && style.MetricsOfPrimaryFont().CapHeight
          && blockStyle.MetricsOfPrimaryFont().CapHeight)
      {
        // Its cap height spans the lines above its last and the block's cap height on that one: the size that
        // scales its cap height there.
        style.SetLineBoxSizing(LineBoxSizing::InitialLetter);
        auto linesAbove = (initialLetter.Height() - 1)
                          * static_cast<float>(static_cast<int32>(blockStyle.ComputedLineHeight()));
        auto blockCapHeight = blockStyle.MetricsOfPrimaryFont().RoundedCapHeight();
        auto capHeightPerSize = *style.MetricsOfPrimaryFont().CapHeight / style.ComputedFontSize();
        auto description = style.GetFontDescription();
        auto size = (linesAbove + static_cast<float>(blockCapHeight)) / capHeightPerSize;
        description.SpecifiedSize = size;
        description.SetComputedSize(size);
        style.SetFontDescription(krys::move(description));
      }
      style.SetDisplay(style.UsedFloat() != css::computed::Float::None ? css::computed::Display::Block
                                                                       : css::computed::Display::Inline);
      style.SetPosition(css::computed::PositionType::Static);
      return style;
    }

    /// @brief The style of an anonymous ruby container or ruby base box in a box styled @p parentStyle: a
    /// base's text doesn't wrap, as the render tree's doesn't. (Its ruby container is already isolated for
    /// bidi.)
    KRYS_NODISCARD css::ComputedStyle BoxTreeAnonymousRubyStyle(const css::ComputedStyle &parentStyle,
                                                                css::computed::Display display) noexcept
    {
      auto style = CreateAnonymousStyleWithDisplay(parentStyle, display);
      if (display == css::computed::Display::RubyBase)
      {
        style.SetTextWrapMode(css::computed::TextWrapMode::NoWrap);
      }
      return style;
    }

    KRYS_NODISCARD bool IsFieldsetElement(const Element &element) noexcept
    {
      const auto *htmlElement = DynamicDowncast<HTMLElement>(element);
      return htmlElement && Is<HTMLFieldSetElement>(*htmlElement);
    }

    /// @brief The display of a `fieldset`'s box with display @p display: a block container's in place of an
    /// inline box's, a list item's, a table's or one of its parts', as it's always a block, flex or grid
    /// container.
    KRYS_NODISCARD css::computed::Display FieldsetDisplay(css::computed::Display display) noexcept
    {
      switch (display)
      {
        case css::computed::Display::Inline:
        case css::computed::Display::InlineTable:      return css::computed::Display::InlineBlock;
        case css::computed::Display::ListItem:
        case css::computed::Display::Table:
        case css::computed::Display::TableRowGroup:
        case css::computed::Display::TableHeaderGroup:
        case css::computed::Display::TableFooterGroup:
        case css::computed::Display::TableRow:
        case css::computed::Display::TableColumnGroup:
        case css::computed::Display::TableColumn:
        case css::computed::Display::TableCell:
        case css::computed::Display::TableCaption:     return css::computed::Display::Block;
        default:                                       return display;
      }
    }

    /// @brief The image that @p image shows: itself, or the one an `image-set()` chose.
    KRYS_NODISCARD StyleImage *ShownStyleImage(StyleImage *image) noexcept
    {
      auto *selected = image ? image->SelectedImage() : nullptr;
      return selected ? selected : image;
    }

    /// @brief What the document's last box tree knows of the boxes that are taken from it.
    struct PreviousBoxes
    {
      const HashMap<const Node *, const Box *> &Boxes;
      const HashMap<const Box *, utf8_string> &LastCharacters;
      uint64 FragmentsId;

      /// @brief What notes where they were, if they may go back.
      BoxTree::MovedBoxes *Moved {nullptr};
    };

    /// @brief Has @p box and those it's in made again for the next box tree.
    void ForbidReuse(Box &box) noexcept
    {
      if (auto *parent = Is<InitialContainingBlock>(box) ? nullptr : &const_cast<ElementBox &>(box.Parent()))
      {
        parent->ForgetCachedLayouts();
      }
      for (auto *current = &box; !Is<InitialContainingBlock>(*current);
           current = &const_cast<ElementBox &>(current->Parent()))
      {
        current->SetIsReusable(false);
      }
    }

    /// @brief The style of the box that holds what's in an outermost `<svg>` styled @p style.
    KRYS_NODISCARD css::ComputedStyle SVGContentStyle(const css::ComputedStyle &style) noexcept
    {
      auto contentStyle = CreateAnonymousStyleWithDisplay(style, css::computed::Display::Block);
      // Its line decorations are its own box's, which this one is in.
      contentStyle.SetVectorEffect(style.VectorEffect());
      return contentStyle;
    }

    /// @brief Has an SVG image's root, whose box's style is @p style, fill the @p size it's shown at.
    void SetImageRootSize(css::ComputedStyle &style, SizeI size) noexcept
    {
      style.SetWidth(css::computed::PreferredSize::Fixed {static_cast<float>(size.Width())});
      style.SetHeight(css::computed::PreferredSize::Fixed {static_cast<float>(size.Height())});
      style.SetMinWidth(css::keywords::Auto {});
      style.SetMinHeight(css::keywords::Auto {});
      style.SetMaxWidth(css::keywords::None {});
      style.SetMaxHeight(css::keywords::None {});
      style.SetBoxSizing(css::computed::BoxSizing::ContentBox);
    }

    /// @brief Boxes on their way into the one they're in, which mostly holds a few.
    using BoxList = SmallList<UniquePtr<Box>, 8>;

    struct BoxTreeBuilder
    {
      Document &Document;
      HashMap<const Box *, utf8_string> &MarkerTexts;
      HashMap<const Box *, MissingImageContent> &MissingImages;
      HashMap<const Box *, const StyleImage *> &GeneratedImages;
      HashMap<const Box *, size_t> &TextOffsets;
      HashMap<const Box *, utf8_string> &LastCharacters;
      /// @brief Whether an element has a `::first-letter` or `::first-line`.
      bool HasFirstLetters {false};
      bool HasFirstLines {false};
      /// @brief Whether an element is in a vertical writing mode.
      bool HasVerticalText {false};
      /// @brief The document's last boxes, if it has any to take.
      Maybe<PreviousBoxes> Previous {};
      /// @brief How many boxes were made that the next box tree can't take: they depend on what's before them
      /// in the document, or are listed apart. It can't take those they're in either.
      size_t UnreusableBoxes {0};
      /// @brief The tree that has the boxes of the elements in the one whose box is being made, if theirs
      /// aren't wanted: boxes of the same kind stand in for them.
      const BoxTree *StandsInFor {nullptr};
      /// @brief Those that do.
      HashSet<const Box *> StandIns {};
      /// @brief The list items made with them, by their boxes, with their styles: their markers aren't made.
      HashMap<const Box *, const css::ComputedStyle *> UnmarkedListItems {};
      /// @brief How many times PreviousCharacter was given a value.
      size_t CharacterChanges {0};

      /// @brief Whether a grid container has a `subgrid` axis.
      bool HasSubgrids {false};

      /// @brief The last ordinal value given in each list, by its owner.
      HashMap<const Element *, int32> ListValues {};

      /// @brief The character before the next text, for `text-transform: capitalize`: the last of the text
      /// before it in tree order, past inline boxes and out-of-flow boxes, or a space after any other box.
      utf8_string PreviousCharacter {u8" "};

      /// @brief A CSS counter: its name, the element that instantiated it, and its value.
      /// @see https://drafts.csswg.org/css-lists-3/#css-counter
      struct BoxTreeCounter
      {
        CSSOMStringAtom Name;
        const Element *Origin;
        int32 Value;
      };

      /// @brief Each element's CSS counters set, once it's been given one, in tree order.
      HashMap<const Element *, List<BoxTreeCounter>> CounterSets {};

      /// @brief The last element given a counters set, in tree order.
      const Element *LastCounterElement {nullptr};

      /// @brief The text each text box was made from, before `text-transform`, where that changed it.
      HashMap<const Box *, utf8_string> UntransformedTexts {};

      /// @brief How deeply quotes are nested at this point in tree order.
      /// @see https://drafts.csswg.org/css-content-3/#quote-values
      int32 QuoteDepth {0};

      /// @brief Whether the boxes being created are an outermost `<svg>`'s content.
      bool IsInSVG {false};

      /// @brief Whether they're in an SVG element that's only painted where it's referred to, such as
      /// `<defs>`.
      bool IsInHiddenSVG {false};

      /// @brief Whether they're in a `<text>`, whose elements generate inline boxes.
      bool IsInSVGText {false};

      /// @brief The boxes of the elements in the top layer, which go in the initial containing block.
      /// @see https://drafts.csswg.org/css-position-4/#top-styling
      HashMap<const Element *, UniquePtr<Box>> TopLayerBoxes {};

      /// @brief The initial containing blocks of what's in the `<foreignObject>`s.
      List<InitialContainingBlock *> ForeignRoots {};

      /// @brief The same of the `<text>`s.
      List<InitialContainingBlock *> SVGTextRoots {};

      void SetPreviousCharacter(utf8_string character) noexcept
      {
        PreviousCharacter = krys::move(character);
        ++CharacterChanges;
      }

      /// @brief The box that @p element had in the last box tree, taken from it with all that's in it, if
      /// nothing about them can be different. It's null if not, or if it had none.
      KRYS_NODISCARD UniquePtr<Box> TakePreviousBox(const Element &element) noexcept
      {
        // Those of the top layer's elements are listed apart.
        if (!Previous || IsInSVG || IsInSVGText || element.IsInTopLayer() || !element.LayoutMarks().empty())
        {
          return nullptr;
        }
        auto it = Previous->Boxes.find(&element);
        if (it == Previous->Boxes.end() || !it->second->IsReusable())
        {
          return nullptr;
        }
        auto &previousBox = const_cast<Box &>(*it->second);
        auto box = UniquePtr<Box> {};
        if (Previous->Moved)
        {
          // The lines that the last one's are laid out by have its text's boxes, and those among them.
          if (previousBox.IsInlineBox() || previousBox.IsLineBreakBox())
          {
            return nullptr;
          }
          box = Previous->Moved->Take(previousBox);
          box->ForgetLayout();
        }
        else
        {
          // What it was in may have it among its inline content.
          const_cast<ElementBox &>(previousBox.Parent()).ForgetCachedLayouts();
          box = previousBox.RemoveFromParent();
          box->ForgetLayout();
          if (auto *elementBox = DynamicDowncast<ElementBox>(*box))
          {
            elementBox->TakeFragments(Previous->FragmentsId);
          }
        }
        box->SetIsTaken(true);
        auto last = Previous->LastCharacters.find(box.get());
        if (last == Previous->LastCharacters.end())
        {
          SetPreviousCharacter(u8" ");
        }
        else if (!last->second.empty())
        {
          SetPreviousCharacter(last->second);
        }
        return box;
      }

      /// @brief A box that's treated as @p box, @p element's, is by what it's put in, but holds nothing.
      KRYS_NODISCARD UniquePtr<Box> CreateStandIn(Element &element, const Box &box) noexcept
      {
        auto attributes = Box::ElementAttributes {box.GetNodeType(), Box::AnonymousBox::No};
        auto style = css::ComputedStyle::Clone(box.Style());
        auto standIn = box.IsReplacedBox()
                         ? CreateUnique<ElementBox>(krys::move(attributes), ElementBox::ReplacedAttributes {},
                                                    krys::move(style))
                         : CreateUnique<ElementBox>(krys::move(attributes), krys::move(style));
        if (box.IsMathBox())
        {
          standIn->SetIsMathBox();
        }
        standIn->SetGeneratingNode(element);
        StandIns.insert(standIn.get());
        return standIn;
      }

      /// @brief Notes the pseudo-elements that @p style has of those looked for once the boxes are made.
      void NotePseudoElements(const css::ComputedStyle &style) noexcept
      {
        HasFirstLetters = HasFirstLetters || style.HasPseudoStyle(css::PseudoElementType::FirstLetter);
        HasFirstLines = HasFirstLines || style.HasPseudoStyle(css::PseudoElementType::FirstLine);
        HasVerticalText = HasVerticalText || style.GetWritingMode().IsVertical();
      }

      /// @brief Lets the next box tree take @p box, which @p element generated, if all that's in it was made
      /// since there were @p unreusableBoxes and @p characterChanges, and none of it depends on what's
      /// before.
      void AllowReuse(Box &box, const Element &element, size_t unreusableBoxes,
                      size_t characterChanges) noexcept
      {
        if (UnreusableBoxes != unreusableBoxes || IsInSVG || IsInSVGText || box.GeneratingNode() != &element)
        {
          return;
        }
        box.SetIsReusable(true);
        if (CharacterChanges == characterChanges)
        {
          LastCharacters.insert_or_assign(&box, utf8_string {});
        }
        else if (PreviousCharacter != u8" ")
        {
          LastCharacters.insert_or_assign(&box, PreviousCharacter);
        }
      }

      /// @brief Notes that @p box starts, for the next text's previous character.
      void StartBox(const Box &box) noexcept
      {
        if (!box.IsFloatingOrOutOfFlowPositioned() && (!box.IsInlineBox() || box.IsLineBreakBox()))
        {
          SetPreviousCharacter(u8" ");
        }
      }

      KRYS_NODISCARD UniquePtr<Box> CreateBox(Node &node, const css::ComputedStyle &parentStyle) noexcept
      {
        if (auto *text = DynamicDowncast<web::Text>(node))
        {
          return CreateTextBox(*text, parentStyle);
        }
        auto *element = DynamicDowncast<Element>(node);
        auto *style = element ? BoxTreeStyleOf(*element) : nullptr;
        if (!style)
        {
          return nullptr;
        }

        if (auto *htmlElement = DynamicDowncast<HTMLElement>(*element))
        {
          if (auto *image = DynamicDowncast<HTMLImageElement>(*htmlElement))
          {
            auto *replacement = ContentReplacementImage(*style);
            return replacement && !replacement->ErrorOccurred()
                     ? CreateContentImageBox(*image, *replacement, *style)
                     : CreateImageBox(*image, *style);
          }
          if (auto *input = DynamicDowncast<HTMLInputElement>(*htmlElement); input && input->IsImageButton())
          {
            const auto *loader = input->ImageLoaderIfExists();
            auto *image = loader ? loader->Image() : nullptr;
            return CreateImageBox(*input, *style, image, input->AltText(), image ? image->Url() : net::Url {},
                                  1.f);
          }
          if (auto *canvas = DynamicDowncast<HTMLCanvasElement>(*htmlElement))
          {
            return CreateCanvasBox(*canvas, *style);
          }
        }

        // SVG is laid out in its outermost `<svg>`'s box, and is left out anywhere else.
        if (auto *svgElement = DynamicDowncast<SVGElement>(*element))
        {
          if (IsInSVGText)
          {
            return CreateSVGTextSpanBox(*svgElement, *style);
          }
          if (IsInSVG)
          {
            return CreateSVGContentBox(*svgElement, *style);
          }
          auto *svg = DynamicDowncast<SVGSvgElement>(*svgElement);
          return svg && svgElement->IsValid() && svg->IsOutermostSVGSVGElement() ? CreateSvgBox(*svg, *style)
                                                                                 : nullptr;
        }

        if (style->Display() == css::computed::Display::None)
        {
          return nullptr;
        }

        // A float's or an absolutely positioned box's display is blockified. A text control, button, menu,
        // list box or file input is laid out by its own rules, whatever its inner display type.
        auto display = style->Display();
        auto isButton = HasButtonLayout(*element, display);
        const auto *menuList = MenuListOf(element);
        auto isListBox = ListBoxOf(element) != nullptr;
        auto isProgressBar = ThemedProgressBarOf(element, *style) != nullptr;
        if (isButton || menuList || isListBox || isProgressBar || TextControlOf(element)
            || FileInputOf(element))
        {
          display = css::computed::IsInlineType(display) ? css::computed::Display::InlineBlock
                                                         : css::computed::Display::Block;
        }
        else if (SliderOf(element))
        {
          display = css::computed::IsInlineType(display) ? css::computed::Display::InlineFlex
                                                         : css::computed::Display::Flex;
        }
        auto isFieldset = IsFieldsetElement(*element);
        if (isFieldset)
        {
          display = FieldsetDisplay(display);
        }
        auto mathType = MathLayoutTypeOf(element, display);
        if (mathType != MathLayoutType::None && display == css::computed::Display::Inline)
        {
          display = css::computed::Display::InlineBlock;
        }
        // An image as its `content` replaces any other element that isn't laid out by rules of its own. (A
        // pseudo-element's is its content.)
        if (auto *replacement = ContentReplacementImage(*style);
            replacement && !isButton && !menuList && !isListBox && !isProgressBar && !isFieldset
            && !TextControlOf(element) && !FileInputOf(element) && !SliderOf(element)
            && !Is<MathMLElement>(*element) && !Is<PseudoElement>(*element))
        {
          return CreateContentImageBox(*element, *replacement, *style);
        }
        auto isListItem = display == css::computed::Display::ListItem;
        auto isBlock = display == css::computed::Display::Block || display == css::computed::Display::FlowRoot
                       || display == css::computed::Display::InlineBlock || isListItem
                       || display == css::computed::Display::TableCell
                       || display == css::computed::Display::TableCaption
                       || display == css::computed::Display::RubyAnnotation
                       || display == css::computed::Display::RubyBlock;
        auto isTable =
          display == css::computed::Display::Table || display == css::computed::Display::InlineTable;
        auto isRowGroup = display == css::computed::Display::TableRowGroup
                          || display == css::computed::Display::TableHeaderGroup
                          || display == css::computed::Display::TableFooterGroup;
        auto isRow = display == css::computed::Display::TableRow;
        auto isColumnGroup = display == css::computed::Display::TableColumnGroup;
        auto isColumn = display == css::computed::Display::TableColumn;
        auto isFlex = display == css::computed::Display::Flex || display == css::computed::Display::InlineFlex
                      || display == css::computed::Display::Grid
                      || display == css::computed::Display::InlineGrid
                      || display == css::computed::Display::GridLanes
                      || display == css::computed::Display::InlineGridLanes;
        auto isRuby = display == css::computed::Display::Ruby || display == css::computed::Display::RubyBase;
        if (!isBlock && !isTable && !isRowGroup && !isRow && !isColumnGroup && !isColumn && !isFlex && !isRuby
            && display != css::computed::Display::Inline)
        {
          return nullptr;
        }
        auto nodeType =
          isButton || menuList ? Box::NodeType::ImplicitFlexBox : BoxTreeNodeType(Document, *element);
        auto boxStyle = css::ComputedStyle::Clone(*style);
        if (display != boxStyle.Display())
        {
          boxStyle.SetEffectiveDisplay(display);
        }
        ResetTextControlPartSizes(*element, boxStyle);
        if (isListBox)
        {
          // It scrolls its rows itself, whatever its overflow.
          boxStyle.SetOverflowX(css::computed::Overflow::Visible);
          boxStyle.SetOverflowY(css::computed::Overflow::Visible);
        }
        // A line break or word break opportunity in flow is inline, as the render tree has it.
        if ((nodeType == Box::NodeType::LineBreak || nodeType == Box::NodeType::WordBreakOpportunity)
            && !css::computed::IsOutOfFlow(boxStyle.Position()))
        {
          boxStyle.SetDisplay(css::computed::Display::Inline);
        }
        auto box = CreateUnique<ElementBox>(Box::ElementAttributes {nodeType, Box::AnonymousBox::No},
                                            krys::move(boxStyle));
        StartBox(*box);
        if (isTable)
        {
          AppendTableChildren(*box, *element);
        }
        else if (isButton)
        {
          AppendButtonChildren(*box, *element);
        }
        else if (menuList)
        {
          AppendMenuListChildren(*box, *menuList);
        }
        else if (isListBox || isProgressBar)
        {
          // A list box's options and groups are rows it lays out and paints itself, and the theme draws a
          // progress bar's parts.
        }
        else if (isFlex)
        {
          AppendFlexOrGridContainerChildren(*box, *element);
        }
        else if (mathType == MathLayoutType::Space)
        {
        }
        else if (mathType != MathLayoutType::None)
        {
          // A math container's children are blockified, and a token's text is in anonymous blocks.
          AppendBoxesWrappingInlineRuns(
            *box, WrapTablePartsInAnonymousTables(*box, CreateChildBoxes(*element, *box),
                                                  css::computed::Display::Table));
        }
        else if (isRowGroup)
        {
          AppendTableRowGroupChildren(*box, CreateChildBoxes(*element, *box));
        }
        else if (isRow)
        {
          AppendTableRowChildren(*box, CreateChildBoxes(*element, *box));
        }
        else if (isColumnGroup)
        {
          // A column group holds only columns, and a column nothing.
          for (auto &child : CreateChildBoxes(*element, *box))
          {
            if (TablePartOf(*child) == BoxTreeTablePart::Column)
            {
              box->AppendChild(krys::move(child));
            }
            else
            {
              Drop(krys::move(child));
            }
          }
        }
        else if (isColumn)
        {
        }
        else if (display == css::computed::Display::RubyBlock)
        {
          AppendRubyBlockChildren(*box, *element);
        }
        else if (isBlock)
        {
          // A list item's value counts the items before it in its list, so it's taken before theirs.
          auto value = isListItem && !StandsInFor ? Maybe<int32>(ListItemValue(*element, *style)) : null;
          if (isListItem && StandsInFor)
          {
            UnmarkedListItems.insert_or_assign(box.get(), style);
          }
          AppendBlockContainerChildren(*box, *element);
          if (value)
          {
            AddListMarker(*box, *element, *style, *value);
          }
        }
        else
        {
          AppendInlineBoxChildren(*box, *element);
        }
        // Inline content after an in-flow block-level box starts an anonymous block, which the render tree
        // makes before the text in it.
        if (box->IsBlockLevelBox() && box->IsInFlow())
        {
          SetPreviousCharacter(u8" ");
        }
        if (mathType != MathLayoutType::None)
        {
          box->SetIsMathBox();
        }
        if (Is<HTMLLegendElement>(*element))
        {
          // Which legend is a fieldset's depends on those before it.
          ++UnreusableBoxes;
        }
        if (isFieldset)
        {
          box->SetIsFieldset();
          MarkRenderedLegend(*box);
        }
        box->SetGeneratingNode(*element);
        return box;
      }

      /// @brief Marks the rendered legend of @p fieldset, if it has one: the first of its children in normal
      /// flow that's a `legend`'s.
      /// @see https://html.spec.whatwg.org/multipage/rendering.html#rendered-legend
      void MarkRenderedLegend(ElementBox &fieldset) const noexcept
      {
        for (auto *child = fieldset.FirstChild(); child; child = child->NextSibling())
        {
          const auto *element = DynamicDowncast<HTMLElement>(child->GeneratingNode());
          if (element && Is<HTMLLegendElement>(*element) && child->IsInFlow())
          {
            child->SetIsRenderedLegend();
            return;
          }
        }
      }

      /// @brief The style a replaced element styled @p style generates its box with: it's inline or block as
      /// its outer display type is, whatever its inner one, and a table part is inline. Null if it generates
      /// none.
      /// @see https://drafts.csswg.org/css-display-3/#layout-specific-display
      KRYS_NODISCARD static Maybe<css::ComputedStyle>
        ReplacedBoxStyle(const css::ComputedStyle &style) noexcept
      {
        auto display = style.Display();
        if (display == css::computed::Display::None || display == css::computed::Display::Contents)
        {
          return null;
        }
        auto boxStyle = css::ComputedStyle::Clone(style);
        if (display != css::computed::Display::InlineBlock)
        {
          boxStyle.SetEffectiveDisplay(css::computed::IsInlineType(display)
                                           || css::computed::IsInternalTableBox(display)
                                         ? css::computed::Display::Inline
                                         : css::computed::Display::Block);
        }
        return boxStyle;
      }

      /// @brief Gives a replaced box's @p attributes the natural dimensions @p natural at @p zoom, with the
      /// defaults for those it doesn't have.
      static void SetNaturalDimensions(ElementBox::ReplacedAttributes &attributes,
                                       const ImageNaturalDimensions &natural, float zoom) noexcept
      {
        attributes.HasNaturalWidth = natural.Width.has_value();
        attributes.HasNaturalHeight = natural.Height.has_value();
        attributes.IntrinsicSize =
          LayoutSize(LayoutUnit::FromFloatRound(natural.Width.value_or(300) * zoom),
                     LayoutUnit::FromFloatRound(natural.Height.value_or(150) * zoom));
        // A size of 0 leaves it the ratio of its view box.
        if ((natural.Width.value_or(0) <= 0 || natural.Height.value_or(0) <= 0) && !natural.Ratio.IsEmpty())
        {
          attributes.NaturalRatio = static_cast<double>(natural.Ratio.Width()) / natural.Ratio.Height();
        }
      }

      /// @brief Gives a replaced @p element's box, styled @p style, the natural size its size containment
      /// leaves it.
      static void ApplyReplacedSizeContainment(ElementBox::ReplacedAttributes &attributes,
                                               const Element &element,
                                               const css::ComputedStyle &style) noexcept
      {
        // With size containment, its natural size is its `contain-intrinsic-size`, or none, and it has no
        // natural ratio, as the render tree's replaced boxes have it.
        // @see https://drafts.csswg.org/css-contain-2/#containment-size
        auto horizontal = style.GetWritingMode().IsHorizontal();
        auto sizeContained = css::used::ShouldApplySizeContainment(style, element);
        auto anySizeContained = sizeContained || css::used::ShouldApplyInlineSizeContainment(style, element);
        auto containedSize = [&](const auto &size)
        {
          auto length = size.TryLength();
          return LayoutUnit(
            (length ? LayoutUnit {length->ResolveZoom(style.UsedZoomForLength())} : 0_lu).ToFloat()
            * style.UsedZoom());
        };
        if (anySizeContained)
        {
          attributes.ObjectDimensions = attributes.NaturalDimensions();
        }
        if (horizontal ? anySizeContained : sizeContained)
        {
          attributes.IntrinsicSize.SetWidth(containedSize(style.ContainIntrinsicWidth()));
          attributes.HasNaturalWidth = true;
        }
        if (horizontal ? sizeContained : anySizeContained)
        {
          attributes.IntrinsicSize.SetHeight(containedSize(style.ContainIntrinsicHeight()));
          attributes.HasNaturalHeight = true;
        }
        if (anySizeContained)
        {
          attributes.IntrinsicRatio = 0_lu;
          attributes.NaturalRatio = null;
        }
      }

      /// @brief The replaced box of type @p type that @p element, styled @p style, generates: styled
      /// @p boxStyle, with the natural size @p attributes gives or its size containment leaves it.
      KRYS_NODISCARD UniquePtr<ElementBox> CreateReplacedBox(Element &element, Box::NodeType type,
                                                             ElementBox::ReplacedAttributes attributes,
                                                             const css::ComputedStyle &style,
                                                             css::ComputedStyle boxStyle) noexcept
      {
        ApplyReplacedSizeContainment(attributes, element, style);
        auto box = CreateUnique<ElementBox>(Box::ElementAttributes {type, Box::AnonymousBox::No},
                                            krys::move(attributes), krys::move(boxStyle));
        StartBox(*box);
        box->SetGeneratingNode(element);
        return box;
      }

      /// @brief The box showing @p canvas's bitmap, as large as that.
      /// @see https://html.spec.whatwg.org/multipage/canvas.html#the-canvas-element
      KRYS_NODISCARD UniquePtr<Box> CreateCanvasBox(HTMLCanvasElement &canvas,
                                                    const css::ComputedStyle &style) noexcept
      {
        auto boxStyle = ReplacedBoxStyle(style);
        if (!boxStyle)
        {
          return nullptr;
        }
        auto attributes = ElementBox::ReplacedAttributes {.IntrinsicSize = LayoutSize(canvas.Size())};
        attributes.IntrinsicSize.Scale(style.UsedZoom());
        return CreateReplacedBox(canvas, Box::NodeType::ReplacedElement, krys::move(attributes), style,
                                 krys::move(*boxStyle));
      }

      /// @brief The outermost @p svg's box, with its natural dimensions.
      KRYS_NODISCARD UniquePtr<Box> CreateSvgBox(SVGSvgElement &svg, const css::ComputedStyle &style) noexcept
      {
        auto boxStyle = ReplacedBoxStyle(style);
        if (!boxStyle)
        {
          return nullptr;
        }
        auto attributes = ElementBox::ReplacedAttributes {};
        SetNaturalDimensions(attributes, svg.NaturalDimensions(), style.UsedZoom());
        // The root of an SVG image fills what shows the image, whatever its own sizes.
        if (auto size = svg.ImageSize(); !size.IsEmpty())
        {
          SetImageRootSize(*boxStyle, size);
        }
        auto box = CreateReplacedBox(svg, Box::NodeType::ReplacedElement, krys::move(attributes), style,
                                     krys::move(*boxStyle));
        box->SetReplacedContent(CreateSVGContent(svg, style));
        return box;
      }

      /// @brief A box with those of what's in the outermost @p svg.
      KRYS_NODISCARD UniquePtr<ElementBox> CreateSVGContent(SVGSvgElement &svg,
                                                            const css::ComputedStyle &style) noexcept
      {
        auto content = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
          SVGContentStyle(style));
        AppendSVGContentBoxes(*content, svg);
        return content;
      }

      /// @brief The box @p element, which is in an outermost `<svg>`, generates for its layout, with those of
      /// what's in it, or null if it isn't rendered.
      KRYS_NODISCARD UniquePtr<Box> CreateSVGContentBox(SVGElement &element,
                                                        const css::ComputedStyle &style) noexcept
      {
        auto type = SVGFragmentTypeOf(element, style.Display());
        if (!type || (type == SVGFragmentType::ForeignObject && IsInHiddenSVG)
            || !static_cast<Element &>(element).RendererIsNeeded(style))
        {
          return nullptr;
        }
        auto box = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::No},
          css::ComputedStyle::Clone(style));
        box->SetGeneratingNode(element);
        if (type == SVGFragmentType::ForeignObject)
        {
          box->AppendChild(CreateForeignRoot(element, style));
          return box;
        }
        if (type == SVGFragmentType::Text)
        {
          box->AppendChild(CreateSVGTextRoot(element, style));
          return box;
        }
        auto inHiddenSVG = SetForScope(IsInHiddenSVG, IsInHiddenSVG || type == SVGFragmentType::Hidden);
        AppendSVGContentBoxes(*box, element);
        return box;
      }

      /// @brief The initial containing block of @p text, a `<text>` styled @p style, holding the block box
      /// that CSS lays out its lines in.
      /// @see https://svgwg.org/svg2-draft/text.html#TextLayoutAlgorithm
      KRYS_NODISCARD UniquePtr<Box> CreateSVGTextRoot(SVGElement &text,
                                                      const css::ComputedStyle &style) noexcept
      {
        auto inSVGText = SetForScope(IsInSVGText, true);
        auto previousCharacter = SetForScope(PreviousCharacter, utf8_string(u8" "));
        auto block = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::No},
          SVGTextBlockStyle(style));
        block->SetGeneratingNode(text);
        for (auto &child : CreateChildBoxes(text, *block))
        {
          block->AppendChild(krys::move(child));
        }
        auto root = CreateUnique<InitialContainingBlock>(css::ComputedStyle::Create());
        SVGTextRoots.push_back(root.get());
        ++UnreusableBoxes;
        root->AppendChild(krys::move(block));
        return root;
      }

      /// @brief The inline box of @p element, styled @p style, which is in a `<text>`, or null if it isn't
      /// rendered.
      KRYS_NODISCARD UniquePtr<Box> CreateSVGTextSpanBox(SVGElement &element,
                                                         const css::ComputedStyle &style) noexcept
      {
        if (!static_cast<Element &>(element).RendererIsNeeded(style))
        {
          return nullptr;
        }
        auto boxStyle = css::ComputedStyle::Clone(style);
        boxStyle.SetEffectiveDisplay(css::computed::Display::Inline);
        boxStyle.SetPosition(css::computed::PositionType::Static);
        boxStyle.SetFloating(css::computed::Float::None);
        auto box = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::No},
          krys::move(boxStyle));
        box->SetGeneratingNode(element);
        for (auto &child : CreateChildBoxes(element, *box))
        {
          box->AppendChild(krys::move(child));
        }
        return box;
      }

      /// @brief The initial containing block of what's in @p foreignObject, styled @p style, holding the
      /// block box that it generates for CSS to lay out.
      /// @see https://svgwg.org/svg2-draft/embedded.html#ForeignObjectElement
      KRYS_NODISCARD UniquePtr<Box> CreateForeignRoot(SVGElement &foreignObject,
                                                      const css::ComputedStyle &style) noexcept
      {
        auto inSVG = SetForScope(IsInSVG, false);
        auto previousCharacter = SetForScope(PreviousCharacter, utf8_string(u8" "));
        auto box = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::No},
          ForeignObjectBoxStyle(style));
        box->SetGeneratingNode(foreignObject);
        AppendBlockContainerChildren(*box, foreignObject);
        auto root = CreateUnique<InitialContainingBlock>(css::ComputedStyle::Create());
        ForeignRoots.push_back(root.get());
        ++UnreusableBoxes;
        root->AppendChild(krys::move(box));
        return root;
      }

      /// @brief The style of the box a `<foreignObject>` styled @p style generates for CSS to lay out: its
      /// border box fills its positioning rectangle, which is the initial containing block then, whatever
      /// would size or move it elsewhere. With layout containment, it contains everything in it, and is a
      /// formatting context and a stacking context of its own.
      KRYS_NODISCARD static css::ComputedStyle ForeignObjectBoxStyle(const css::ComputedStyle &style) noexcept
      {
        auto boxStyle = css::ComputedStyle::Clone(style);
        boxStyle.SetWidth(css::computed::PreferredSize::Percentage {100});
        boxStyle.SetHeight(css::computed::PreferredSize::Percentage {100});
        boxStyle.SetMinWidth(css::keywords::Auto {});
        boxStyle.SetMinHeight(css::keywords::Auto {});
        boxStyle.SetMaxWidth(css::keywords::None {});
        boxStyle.SetMaxHeight(css::keywords::None {});
        boxStyle.SetBoxSizing(css::computed::BoxSizing::BorderBox);
        boxStyle.SetMarginTop(css::computed::MarginEdge::Fixed {0});
        boxStyle.SetMarginRight(css::computed::MarginEdge::Fixed {0});
        boxStyle.SetMarginBottom(css::computed::MarginEdge::Fixed {0});
        boxStyle.SetMarginLeft(css::computed::MarginEdge::Fixed {0});
        boxStyle.SetFloating(css::computed::Float::None);
        auto contain = boxStyle.Contain();
        contain.Add(css::computed::ContainValue::Layout);
        boxStyle.SetContain(contain);
        return boxStyle;
      }

      void AppendSVGContentBoxes(ElementBox &box, SVGElement &element) noexcept
      {
        auto inSVG = SetForScope(IsInSVG, true);
        for (auto &child : CreateChildBoxes(element, box))
        {
          box.AppendChild(krys::move(child));
        }
      }

      KRYS_NODISCARD static img::ImageOrientation ImageOrientationOf(const css::ComputedStyle &style) noexcept
      {
        return css::ToPlatform<css::computed::ImageOrientation> {}(style.ImageOrientation());
      }

      /// @brief A replaced box showing @p image's image, sized by it once it has loaded.
      KRYS_NODISCARD UniquePtr<Box> CreateImageBox(HTMLImageElement &image,
                                                   const css::ComputedStyle &style) noexcept
      {
        return CreateImageBox(image, style, image.GetCachedImage(), image.AltText(), image.CurrentUrl(),
                              image.ImageDevicePixelRatio());
      }

      /// @brief The box of @p element, which shows the image @p cachedImage from @p url, @p density device
      /// pixels to each of its own, or @p altText without it.
      KRYS_NODISCARD UniquePtr<Box> CreateImageBox(Element &element, const css::ComputedStyle &style,
                                                   CachedImage *cachedImage, Maybe<DOMString> altText,
                                                   net::Url url, float density) noexcept
      {
        auto boxStyle = ReplacedBoxStyle(style);
        if (!boxStyle)
        {
          return nullptr;
        }
        auto attributes = ElementBox::ReplacedAttributes {};
        auto errorOccurred = cachedImage && cachedImage->ErrorOccurred();
        auto missingImage = Maybe<MissingImageContent> {};
        if (!cachedImage || errorOccurred || !cachedImage->HasImage())
        {
          // It shows its alternative text, or once it fails, the broken image icon, as large as they are
          // with some padding, as the render tree's images are.
          missingImage = MissingImageContent {
            .AltText = altText ? utf8_string(*altText) : utf8_string(css::computed::AltFromContent(style)),
            .ShowsBrokenImage = errorOccurred};
          // One that's still loading has no size until it does.
          if (errorOccurred || !cachedImage)
          {
            attributes.IntrinsicSize = MissingImageSize(missingImage->AltText, errorOccurred, style);
          }
          // One that failed keeps a square, or the ratio its width and height attributes give if it shows no
          // text, rather than its size's.
          if (errorOccurred)
          {
            const auto &aspectRatio = style.AspectRatio();
            missingImage->Ratio =
              aspectRatio.IsAutoAndRatio() && missingImage->AltText.empty()
                ? static_cast<float>(aspectRatio.Width().Value / aspectRatio.Height().Value)
                : 1.f;
          }
        }
        else
        {
          attributes.Image = ShareRefPtr(cachedImage->GetImage());
          attributes.ImageUrl = krys::move(url);
          // A source chosen from a srcset by its density covers fewer pixels the denser it is.
          if (auto *svgImage = DynamicDowncast<SVGImage>(*attributes.Image))
          {
            SetNaturalDimensions(attributes,
                                 svgImage->NaturalDimensionsFor(attributes.ImageUrl).ScaledBy(density),
                                 style.UsedZoom());
          }
          else
          {
            attributes.IntrinsicSize =
              cachedImage->ImageSizeForRenderer(nullptr, style.UsedZoom(), CachedImage::IntrinsicSize);
            attributes.IntrinsicSize.Scale(density);
            // Its width and height can be the other way round without the turn its metadata gives it.
            if (auto orientation = ImageOrientationOf(style);
                attributes.Image->Size(orientation) != attributes.Image->Size())
            {
              attributes.IntrinsicSize = attributes.IntrinsicSize.TransposedSize();
            }
          }
        }
        // The quirks that images have in cells are only an `<img>`'s.
        auto nodeType = Is<HTMLImageElement>(Downcast<HTMLElement>(element)) ? Box::NodeType::Image
                                                                             : Box::NodeType::ReplacedElement;
        auto box = CreateReplacedBox(element, nodeType, krys::move(attributes), style, krys::move(*boxStyle));
        if (missingImage)
        {
          MissingImages.insert_or_assign(box.get(), krys::move(*missingImage));
        }
        return box;
      }

      /// @brief The size of an image that failed to load or has no source, as the render tree sizes it: the
      /// broken image icon, or its alternative text if it has some, with 4px of padding each way.
      KRYS_NODISCARD static LayoutSize MissingImageSize(utf8_stringview altText, bool errorOccurred,
                                                        const css::ComputedStyle &style) noexcept
      {
        constexpr auto padding = 4;
        auto size = SizeI(padding, padding);
        if (altText.empty() && !errorOccurred)
        {
          // With no source and no text, it shows nothing.
          return {};
        }
        if (altText.empty())
        {
          auto [brokenImage, scaleFactor] = CachedImage::BrokenImage(style.DeviceScaleFactor());
          auto iconSize = brokenImage->Size();
          iconSize.Scale(1 / scaleFactor);
          size = SizeI(static_cast<int32>(padding + iconSize.Width() * style.UsedZoom()),
                       static_cast<int32>(padding + iconSize.Height() * style.UsedZoom()));
        }
        else
        {
          // At most 1024px wide and 256px high.
          const auto &font = style.GetFontCascade();
          auto textWidth = std::min(std::ceil(font.Width(TextRun {.Text = altText})), 1'024.f);
          size = size.ExpandedTo(SizeI(padding + static_cast<int32>(textWidth),
                                       padding + std::min(font.MetricsOfPrimaryFont().RoundedHeight(), 256)));
        }
        return LayoutSize(size);
      }

      /// @brief The ordinal value of the list item @p item: its `list-item` counter's `counter-set`, or else
      /// the previous item's value in its list (or the list's start) plus its increment, 1, or -1 in a
      /// reversed list.
      /// @see https://html.spec.whatwg.org/multipage/grouping-content.html#ordinal-value
      KRYS_NODISCARD int32 ListItemValue(const Element &item, const css::ComputedStyle &style) noexcept
      {
        ++UnreusableBoxes;
        auto *owner = BoxTreeListOwner(item);
        auto *htmlOwner = owner ? DynamicDowncast<HTMLElement>(*owner) : nullptr;
        auto *orderedList = htmlOwner ? DynamicDowncast<HTMLOListElement>(*htmlOwner) : nullptr;
        auto defaultIncrement = orderedList && orderedList->IsReversed() ? -1 : 1;
        auto it = ListValues.find(owner);
        auto previous = 0;
        if (it != ListValues.end())
        {
          previous = it->second;
        }
        else if (auto *ownerStyle = owner ? owner->ExistingComputedStyle() : nullptr;
                 ownerStyle && ownerStyle->GetCounters().EffectsOn(u8"list-item").Reset)
        {
          previous = *ownerStyle->GetCounters().EffectsOn(u8"list-item").Reset;
        }
        else if (orderedList)
        {
          previous = orderedList->StartValue() - defaultIncrement;
        }
        auto effects = style.GetCounters().EffectsOn(u8"list-item");
        auto value = effects.Set     ? *effects.Set
                     : effects.Reset ? *effects.Reset + effects.Increment.value_or(defaultIncrement)
                                     : previous + effects.Increment.value_or(defaultIncrement);
        // counter-reset starts a nested counter, which the list's doesn't count.
        if (!effects.Reset)
        {
          ListValues.insert_or_assign(owner, value);
        }
        return value;
      }

      /// @brief The style of the marker of a `::before` or `::after` that's a list item, whose style is
      /// @p style: as the user agent style sheet has it.
      // FIXME: `::before::marker` and `::after::marker` can't be styled.
      KRYS_NODISCARD static css::ComputedStyle
        MarkerStyleOfPseudoElement(const css::ComputedStyle &style) noexcept
      {
        auto markerStyle = css::ComputedStyle::Create();
        css::Inheritance::Inherit(markerStyle, style);
        auto fontDescription = style.GetFontDescription();
        fontDescription.Variants.NumericSpacing = FontVariantNumericSpacing::TabularNumbers;
        markerStyle.SetFontDescription(krys::move(fontDescription));
        markerStyle.SetUnicodeBidi(css::computed::UnicodeBidi::Isolate);
        markerStyle.SetWhiteSpaceCollapse(css::computed::WhiteSpaceCollapse::Preserve);
        markerStyle.SetTextWrapMode(css::computed::TextWrapMode::NoWrap);
        markerStyle.SetTextTransform(css::keywords::None {});
        return markerStyle;
      }

      /// @brief Gives the list item @p box its marker, `::marker`, at the start of its first line, unless its
      /// `list-style-type` is none.
      /// @see https://drafts.csswg.org/css-lists-3/#marker-pseudo
      void AddListMarker(ElementBox &box, Element &item, const css::ComputedStyle &style,
                         int32 value) noexcept
      {
        const auto *markerStyle =
          style.GetCachedPseudoStyle(css::PseudoElementIdentifier {css::PseudoElementType::Marker});
        auto ownMarkerStyle = Maybe<css::ComputedStyle> {};
        if (!markerStyle && Is<PseudoElement>(item))
        {
          markerStyle = &ownMarkerStyle.emplace(MarkerStyleOfPseudoElement(style));
        }
        if (!markerStyle)
        {
          return;
        }
        // A list-style-image replaces the list-style-type unless it failed to load, as large as the image
        // (and empty until it loads), as the render tree's markers are.
        // Without a natural size, as a gradient is, it's as large as a bullet: half the ascent square.
        auto *markerImage = ShownStyleImage(markerStyle->ListStyleImage().TryStyleImage().get());
        if (markerImage && markerImage->ErrorOccurred())
        {
          markerImage = nullptr;
        }
        auto isGenerated = markerImage && markerImage->IsGeneratedImage();
        auto *cachedImage = markerImage ? markerImage->GetCachedImage() : nullptr;
        if (style.ListStyleType().IsNone() && !cachedImage && !isGenerated)
        {
          return;
        }
        auto attributes = EnumSet<ElementBox::ListMarkerAttribute> {};
        if (markerStyle->ListStylePosition() != css::computed::ListStylePosition::Inside)
        {
          attributes.Add(ElementBox::ListMarkerAttribute::Outside);
        }
        UniquePtr<ElementBox> marker;
        if (cachedImage || isGenerated)
        {
          attributes.Add(ElementBox::ListMarkerAttribute::Image);
          auto replaced = ElementBox::ReplacedAttributes {};
          auto bulletWidth = LayoutUnit(markerStyle->MetricsOfPrimaryFont().RoundedAscent()) / 2;
          auto *svgImage = cachedImage ? DynamicDowncast<SVGImage>(cachedImage->GetImage()) : nullptr;
          if (isGenerated && !markerImage->ImageHasNaturalDimensions())
          {
            replaced.IntrinsicSize = LayoutSize(bulletWidth, bulletWidth);
          }
          else if (svgImage)
          {
            replaced.ImageUrl = markerImage->Url().Resolved;
            replaced.IntrinsicSize =
              LayoutSize(svgImage->NaturalDimensionsFor(replaced.ImageUrl)
                           .ScaledBy(markerStyle->UsedZoom() / markerImage->ImageScaleFactor())
                           .SizeFor(null, null, SizeF(LayoutSize(bulletWidth, bulletWidth))));
          }
          else
          {
            replaced.IntrinsicSize = LayoutSize(
              markerImage->ImageSize(nullptr, markerStyle->UsedZoom(), ImageOrientationOf(*markerStyle)));
          }
          if (cachedImage && cachedImage->HasImage())
          {
            replaced.Image = ShareRefPtr(cachedImage->GetImage());
          }
          marker = CreateUnique<ElementBox>(
            Box::ElementAttributes {Box::NodeType::ListMarker, Box::AnonymousBox::No}, krys::move(replaced),
            css::ComputedStyle::Clone(*markerStyle));
          marker->SetListMarkerAttributes(attributes);
          MarkerTexts.insert_or_assign(marker.get(), utf8_string {});
          if (isGenerated)
          {
            GeneratedImages.insert_or_assign(marker.get(), markerImage);
            ++UnreusableBoxes;
          }
        }
        else
        {
          marker = CreateUnique<ElementBox>(
            Box::ElementAttributes {Box::NodeType::ListMarker, Box::AnonymousBox::No}, attributes,
            css::ComputedStyle::Clone(*markerStyle));
          MarkerTexts.insert_or_assign(marker.get(), MarkerText(item, *markerStyle, value));
        }
        marker->SetGeneratingNode(item);

        // An inside marker goes in the item's first line, unless its first child is an element's block box.
        auto [parent, fallback] = BoxTreeMarkerParent(box);
        if (!attributes.contains(ElementBox::ListMarkerAttribute::Outside))
        {
          fallback = nullptr;
          if (auto *first = box.FirstInFlowChild();
              first && first->IsBlockLevelBox() && !first->IsAnonymous())
          {
            parent = nullptr;
          }
        }
        if (parent || fallback)
        {
          auto &markerParent = parent ? *parent : *fallback;
          markerParent.InsertChild(krys::move(marker), nullptr);
          // What it's in isn't up to that alone, and may have been taken from the last tree without it.
          markerParent.ForgetCachedLayouts();
          for (auto *around = &markerParent; around != &box;
               around = &const_cast<ElementBox &>(around->Parent()))
          {
            around->SetIsReusable(false);
          }
          return;
        }
        if (box.FirstChild() && !box.FirstInFlowChild())
        {
          // With only floats and positioned boxes, they're on the marker's line.
          box.InsertChild(krys::move(marker), nullptr);
          return;
        }
        // The item holds only block-level boxes: the marker gets a line of its own, in an anonymous block
        // box, with the floats and positioned boxes before them.
        auto anonymousBlock = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
          CreateAnonymousStyleWithDisplay(style, css::computed::Display::Block));
        anonymousBlock->AppendChild(krys::move(marker));
        while (box.FirstChild() && !box.FirstChild()->IsInFlow())
        {
          anonymousBlock->AppendChild(box.FirstChild()->RemoveFromParent());
        }
        box.InsertChild(krys::move(anonymousBlock), nullptr);
      }

      /// @brief The text of a marker in @p style for the list item @p item, whose ordinal value is @p value:
      /// a string `list-style-type`'s string, or its counter style's representation of the value with its
      /// prefix and suffix (for a bullet, the character it's drawn in place of).
      KRYS_NODISCARD static utf8_string MarkerText(const Element &item, const css::ComputedStyle &style,
                                                   int32 value) noexcept
      {
        const auto &listStyleType = style.ListStyleType();
        if (auto string = listStyleType.TryString())
        {
          return MarkerTextInOrder(string->View(), {}, style);
        }
        auto counterStyle = listStyleType.TryCounterStyle();
        if (!counterStyle)
        {
          return {};
        }
        auto counter = css::ResolvedCounterStyleFor(item, counterStyle->Identifier.Value);
        StringBuilder text;
        text.Append(counter->Prefix().Text, counter->Text(value, style.GetWritingMode()));
        return MarkerTextInOrder(krys::move(text).ToString(), counter->Suffix().Text, style);
      }

      /// @brief @p content then @p suffix, a marker's with @p style, in the order they show in from the left:
      /// the bidirectional algorithm doesn't run on markers, so its direction is that of its first
      /// character, and its suffix's is the style's.
      KRYS_NODISCARD static utf8_string MarkerTextInOrder(utf8_stringview content, utf8_stringview suffix,
                                                          const css::ComputedStyle &style) noexcept
      {
        auto append = [](StringBuilder &builder, utf8_stringview part, bool reverses)
        {
          List<char32> characters;
          for (auto it = text::CodePointIterator(part); !it.AtEnd(); ++it)
          {
            characters.push_back(*it);
          }
          if (reverses)
          {
            std::ranges::reverse(characters);
          }
          for (auto character : characters)
          {
            builder.Append(character);
          }
        };
        auto first = content.empty() ? text::BidiClass::LeftToRight
                                     : text::GetBidiClass(*text::CodePointIterator(content));
        auto textIsRtl = first == text::BidiClass::RightToLeft || first == text::BidiClass::RightToLeftArabic;
        auto suffixIsRtl = !style.GetWritingMode().IsBidiLTR();
        StringBuilder ordered;
        if (suffixIsRtl)
        {
          append(ordered, suffix, true);
        }
        append(ordered, content, textIsRtl);
        if (!suffixIsRtl)
        {
          append(ordered, suffix, false);
        }
        return krys::move(ordered).ToString();
      }

      KRYS_NODISCARD UniquePtr<Box> CreateTextBox(web::Text &text,
                                                  const css::ComputedStyle &parentStyle) noexcept
      {
        // An inline box combines the white space that it holds alone.
        auto isAtEdge = parentStyle.Display() != css::computed::Display::Inline
                        && (!text.PreviousSibling() || !text.NextSibling());
        auto box = CreateTextBox(text.Data(), parentStyle, isAtEdge, true);
        if (box)
        {
          box->SetGeneratingNode(text);
        }
        return box;
      }

      /// @brief What @p content, text in @p style that follows PreviousCharacter, shows: transformed as
      /// `white-space-collapse` and `text-transform` ask, as the render tree's is.
      KRYS_NODISCARD utf8_string TransformedText(const css::ComputedStyle &style,
                                                 utf8_stringview content) const noexcept
      {
        return ApplyTextTransform(style, TransformWhiteSpace(style, utf8_string(content)), PreviousCharacter);
      }

      /// @brief A text box showing @p content, styled from @p parentStyle, or null if @p content is empty.
      /// @p isAtEdge is whether it's first or last in a block container, where white space can collapse away,
      /// and @p isNodes whether @p content is a text node's.
      KRYS_NODISCARD UniquePtr<Box> CreateTextBox(utf8_stringview content,
                                                  const css::ComputedStyle &parentStyle,
                                                  bool isAtEdge = false, bool isNodes = false) noexcept
      {
        if (content.empty())
        {
          return nullptr;
        }
        auto style = CreateAnonymousStyleWithDisplay(parentStyle, css::computed::Display::Inline);
        // The lengths in SVG text aren't zoomed.
        style.SetUseSVGZoomRulesForLength(parentStyle.UseSVGZoomRulesForLength());
        auto transformed = TransformedText(style, content);
        if (!transformed.empty())
        {
          auto start = transformed.size() - 1;
          while (start > 0 && (transformed[start] & 0xC0) == 0x80)
          {
            --start;
          }
          SetPreviousCharacter(transformed.substr(start));
        }
        // A password's characters are each shown as a bullet.
        // @see https://html.spec.whatwg.org/multipage/input.html#password-state-(type=password)
        if (style.TextSecurity() == css::computed::TextSecurity::Disc)
        {
          StringBuilder masked;
          for (text::CodePointIterator it(utf8_stringview {transformed}); !it.AtEnd(); ++it)
          {
            masked.Append(text::Bullet);
          }
          transformed = krys::move(masked).ToString();
        }
        auto characteristics = TextContentCharacteristics(transformed, style);
        // `text-combine-upright` sets it one em wide across the line, in vertical typographic modes only, as
        // the render tree's combined text is. White space that collapses away isn't combined.
        // @see https://drafts.csswg.org/css-writing-modes-4/#text-combine-upright
        auto isCombined = style.TextCombine() != css::computed::TextCombineUpright::None
                          && style.GetWritingMode().IsVerticalTypographic() && !transformed.empty()
                          && !(isAtEdge && IsCollapsibleWhiteSpace(transformed, style));
        auto changed = utf8_stringview(transformed) != content;
        auto box = CreateUnique<InlineTextBox>(transformed, isCombined, characteristics, krys::move(style));
        if (changed)
        {
          UntransformedTexts.insert_or_assign(box.get(), utf8_string(content));
        }
        // What generated text was made from isn't kept, and a word goes on from the text before it.
        if ((changed && !isNodes)
            || box->Style().TextTransform().Contains(css::computed::TextTransformValue::Capitalize))
        {
          ++UnreusableBoxes;
        }
        return box;
      }

      /// @brief Whether the search for a first letter passes @p box over: what isn't in the flow, a list
      /// marker (which counts as if it weren't), a ruby annotation, or collapsible white space.
      /// @see https://drafts.csswg.org/css-pseudo-4/#first-letter-application
      KRYS_NODISCARD static bool IsPassedOverForFirstLetter(const Box &box) noexcept
      {
        const auto *text = DynamicDowncast<InlineTextBox>(box);
        return box.IsListMarkerBox() || box.IsFloatingOrOutOfFlowPositioned()
               || box.Style().Display() == css::computed::Display::RubyAnnotation
               || (text && IsCollapsibleWhiteSpace(text->Content(), text->Style()));
      }

      /// @brief The text box that starts the first line of @p container, a block container with a
      /// `::first-letter`, through the inline boxes and blocks it starts with; or null if something else
      /// starts it, nothing does, or a block container with a `::first-letter` of its own takes it.
      /// @param[out] isEmpty If not null, whether nothing starts it.
      /// @see https://drafts.csswg.org/css-pseudo-4/#first-letter-application
      KRYS_NODISCARD InlineTextBox *FirstLetterText(const ElementBox &container,
                                                    bool *isEmpty = nullptr) noexcept
      {
        for (const auto *child = container.FirstChild(); child; child = child->NextSibling())
        {
          if (IsPassedOverForFirstLetter(*child))
          {
            continue;
          }
          if (const auto *text = DynamicDowncast<InlineTextBox>(*child))
          {
            return const_cast<InlineTextBox *>(text);
          }
          const auto *element = DynamicDowncast<ElementBox>(*child);
          if (!element
              || (element->Style().HasPseudoStyle(css::PseudoElementType::FirstLetter)
                  && element->IsBlockContainer()))
          {
            return nullptr;
          }
          auto isElementEmpty = false;
          if (auto *text = FirstLetterText(*element, &isElementEmpty))
          {
            return text;
          }
          // It goes on after an empty inline box, but not after a block: only one that holds nothing but the
          // list marker, which might not be there.
          auto holdsOnlyMarker = [&]
          {
            for (const auto *box = element->FirstChild(); box; box = box->NextSibling())
            {
              if (!IsPassedOverForFirstLetter(*box))
              {
                return false;
              }
            }
            return element->IsAnonymous();
          };
          if (!isElementEmpty || element->IsLineBreakBox() || !(element->IsInlineBox() || holdsOnlyMarker()))
          {
            return nullptr;
          }
        }
        if (isEmpty)
        {
          *isEmpty = true;
        }
        return nullptr;
      }

      /// @brief Gives the block containers in @p box, and it, their first letters, innermost first: each is
      /// split off its text into an inline box, or a block box if it floats, before the rest.
      /// @see https://drafts.csswg.org/css-pseudo-4/#first-letter-pseudo
      void SplitFirstLetters(ElementBox &box) noexcept
      {
        for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
        {
          if (const auto *element = DynamicDowncast<ElementBox>(*child))
          {
            SplitFirstLetters(const_cast<ElementBox &>(*element));
          }
        }
        // An `input` or a menu generates no pseudo-elements.
        const auto *node = box.IsImplicitFlexBox() ? box.GeneratingNode() : nullptr;
        if (node && !Is<HTMLButtonElement>(Downcast<HTMLElement>(*node)))
        {
          return;
        }
        if (box.IsAnonymous() || !box.IsBlockContainer() || box.IsReplacedBox()
            || !box.Style().HasPseudoStyle(css::PseudoElementType::FirstLetter))
        {
          return;
        }
        if (auto *text = FirstLetterText(box))
        {
          SplitFirstLetter(*text);
        }
      }

      /// @brief Whether @p block is the box that CSS lays out a `<text>`'s lines in.
      KRYS_NODISCARD bool IsSVGTextBlock(const Box &block) const noexcept
      {
        return !SVGTextRoots.empty() && std::ranges::contains(SVGTextRoots, &block.Parent());
      }

      /// @brief Splits @p text's first letter off it into a box of its own, styled by the `::first-letter`
      /// style its parent's element has for it.
      void SplitFirstLetter(InlineTextBox &text) noexcept
      {
        auto &parent = const_cast<ElementBox &>(text.Parent());
        const Box *styleBox = &parent;
        while (styleBox->IsAnonymous() && !Is<InitialContainingBlock>(*styleBox))
        {
          styleBox = &styleBox->Parent();
        }
        const auto *element = DynamicDowncast<Element>(styleBox->GeneratingNode());
        const auto *elementStyle = element ? element->ExistingComputedStyle() : nullptr;
        const auto *pseudoStyle = elementStyle
                                    ? elementStyle->GetCachedPseudoStyle(
                                        css::PseudoElementIdentifier {css::PseudoElementType::FirstLetter})
                                    : nullptr;
        if (!pseudoStyle)
        {
          return;
        }
        auto untransformed = UntransformedTexts.find(&text);
        auto *textNode = text.GeneratingNode();
        auto content = untransformed != UntransformedTexts.end() ? untransformed->second
                       : textNode ? utf8_string(Downcast<web::Text>(*textNode).Data())
                                  : utf8_string(text.Content());
        auto length = BoxTreeFirstLetterLength(content);
        if (!length)
        {
          return;
        }
        const Box *block = &parent;
        while (!block->IsBlockContainer() && !Is<InitialContainingBlock>(*block))
        {
          block = &block->Parent();
        }
        ForbidReuse(text);
        auto letterBox = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
          BoxTreeFirstLetterStyle(*pseudoStyle, block->Style(), IsSVGTextBlock(*block)));
        SetPreviousCharacter(u8" ");
        if (auto letter = CreateTextBox(utf8_stringview(content).substr(0, length), letterBox->Style()))
        {
          letterBox->AppendChild(krys::move(letter));
        }
        // The text's node is the letter box's too, which stands for its first letter.
        if (textNode)
        {
          letterBox->SetGeneratingNode(*textNode);
        }
        parent.InsertChild(krys::move(letterBox), const_cast<Box *>(text.PreviousSibling()));
        // The rest stays in the text box, transformed after the letter.
        auto rest = utf8_stringview(content).substr(length);
        TextOffsets.insert_or_assign(&text, length);
        UntransformedTexts.insert_or_assign(&text, utf8_string(rest));
        auto transformed = TransformedText(text.Style(), rest);
        auto characteristics = TextContentCharacteristics(transformed, text.Style());
        text.SetContent(krys::move(transformed), characteristics);
      }

      /// @brief Makes the sizes of the parts of a text control's shadow tree that layout decides auto in
      /// @p style, @p element's: the render tree's layout sets them in the style they share.
      static void ResetTextControlPartSizes(const Element &element, css::ComputedStyle &style) noexcept
      {
        const auto *control = TextControlOf(dom::TreeTraversal::ShadowHost(element));
        if (!control)
        {
          return;
        }
        if (&element == control->PlaceholderElement())
        {
          style.SetWidth(css::keywords::Auto {});
          return;
        }
        auto *input = DynamicDowncast<HTMLInputElement>(*control);
        if (&element == control->InnerTextElement().get()
            || (input && (&element == input->ContainerElement() || &element == input->InnerBlockElement())))
        {
          style.SetLogicalHeight(css::keywords::Auto {});
        }
      }

      /// @brief The style @p element generates its box with: a `::before` or `::after` pseudo-element's is
      /// its host's for it.
      KRYS_NODISCARD static const css::ComputedStyle *BoxTreeStyleOf(const Element &element) noexcept
      {
        if (auto *pseudoElement = DynamicDowncast<PseudoElement>(element))
        {
          auto *host = pseudoElement->HostElement();
          auto *hostStyle = host ? host->ExistingComputedStyle() : nullptr;
          return hostStyle ? hostStyle->GetCachedPseudoStyle(
                               css::PseudoElementIdentifier {pseudoElement->GetPseudoElementType()})
                           : nullptr;
        }
        return element.ExistingComputedStyle();
      }

      /// @brief Appends the box @p host's `::before` or `::after` pseudo-element (@p type) generates, if it
      /// has content and a box, to @p children, or with `display: contents` its content's.
      /// @see https://drafts.csswg.org/css-pseudo-4/#generated-content
      void AppendPseudoElementBox(Element &host, css::PseudoElementType type,
                                  const css::ComputedStyle &parentStyle, BoxList &children) noexcept
      {
        // Of MathML, only tokens have generated content, as only they have text, and of SVG elements only
        // those that hold boxes.
        const auto *math = DynamicDowncast<MathMLElement>(host);
        const auto *svg = DynamicDowncast<SVGElement>(host);
        if ((math && !math->IsMathMLToken()) || (svg && !Is<SVGForeignObjectElement>(*svg)))
        {
          return;
        }
        // Text fields, sliders, menus and buttons made by an `<input>` have none, as in Chrome.
        const auto *input = DynamicDowncast<HTMLInputElement>(host);
        if (Is<HTMLTextAreaElement>(host) || MenuListOf(&host)
            || (input && (input->IsTextField() || input->IsTextButton() || input->IsRangeControl())))
        {
          return;
        }
        auto *hostStyle = host.ExistingComputedStyle();
        auto *style =
          hostStyle ? hostStyle->GetCachedPseudoStyle(css::PseudoElementIdentifier {type}) : nullptr;
        if (!style || style->Display() == css::computed::Display::None || !style->Content().IsData())
        {
          return;
        }
        auto &pseudoElement = host.EnsurePseudoElement(type);
        InstantiateCounters(pseudoElement, *style);
        if (style->Display() == css::computed::Display::Contents)
        {
          AppendChildBoxes(pseudoElement, *style, children, true);
          return;
        }
        if (auto box = CreateBox(pseudoElement, parentStyle))
        {
          children.push_back(krys::move(box));
        }
      }

      /// @brief Appends the boxes a pseudo-element's `content` generates, styled from @p style, to
      /// @p children: text, and images.
      /// @see https://drafts.csswg.org/css-content-3/#content-property
      void AppendGeneratedContentBoxes(const Element &pseudoElement, const css::ComputedStyle &style,
                                       BoxList &children) noexcept
      {
        const auto *data = style.Content().TryData();
        if (!data)
        {
          return;
        }
        for (const auto &item : data->List)
        {
          krys::SwitchOn(
            item,
            [&](const css::computed::Content::Counter &counter)
            {
              if (auto box =
                    CreateTextBox(utf8_stringview(CounterText(counter, style, pseudoElement)), style))
              {
                children.push_back(krys::move(box));
              }
            },
            [&](const css::computed::Content::Text &text)
            {
              if (auto box = CreateTextBox(utf8_stringview(text.Value), style))
              {
                children.push_back(krys::move(box));
              }
            },
            [&](const css::computed::Content::Quote &quote)
            { children.push_back(CreateQuoteBox(quote.Value, style)); },
            [&](const css::computed::Content::Image &image)
            {
              if (auto *styleImage = ShownStyleImage(image.Value.Value.get()))
              {
                children.push_back(CreateGeneratedImageBox(*styleImage, style, data->AltText));
              }
            },
            [](const auto &) {});
        }
      }

      /// @brief Gives @p element, whose style is @p style, its CSS counters set: its parent's counters, its
      /// previous sibling's that its parent hasn't, at the values of the element before it in tree order,
      /// then those its `counter-reset`, `counter-increment` and `counter-set` change. A list item increments
      /// `list-item`, by -1 in a reversed list, and a list resets it, as the render tree's do where its style
      /// doesn't.
      /// @see https://drafts.csswg.org/css-lists-3/#creating-a-counter
      void InstantiateCounters(const Element &element, const css::ComputedStyle &style) noexcept
      {
        const Element *parent = nullptr;
        if (auto *pseudoElement = DynamicDowncast<PseudoElement>(element))
        {
          parent = pseudoElement->HostElement();
        }
        else
        {
          parent = element.ParentElement();
        }
        // Style containment scopes counters: inside it, they start afresh.
        // @see https://drafts.csswg.org/css-contain-2/#containment-style
        auto counters = List<BoxTreeCounter> {};
        if (parent && !AppliesStyleContainment(*parent))
        {
          if (auto it = CounterSets.find(parent); it != CounterSets.end())
          {
            counters = it->second;
          }
        }
        if (const auto *sibling = PreviousCounterSibling(element, parent))
        {
          for (const auto &counter : CounterSets[sibling])
          {
            // A sibling's nested counter, which its parent's set hasn't, is in scope after it too.
            if (std::ranges::none_of(counters, [&](const auto &own)
                                     { return own.Name == counter.Name && own.Origin == counter.Origin; }))
            {
              counters.push_back(counter);
            }
          }
        }
        if (LastCounterElement)
        {
          for (const auto &previous : CounterSets[LastCounterElement])
          {
            for (auto &counter : counters)
            {
              if (counter.Name == previous.Name && counter.Origin == previous.Origin)
              {
                counter.Value = previous.Value;
              }
            }
          }
        }

        // An element that generates no box has no effect on them.
        // @see https://drafts.csswg.org/css-lists-3/#counters-without-boxes
        auto hasEffects = style.Display() != css::computed::Display::Contents;
        auto names = hasEffects ? style.GetCounters().Names() : decltype(style.GetCounters().Names()) {};
        auto listItem = CSSOMStringAtom {u8"list-item"};
        auto listItemEffects =
          hasEffects ? ListItemCounterEffects(element, style) : css::computed::CounterEffects {};
        if ((listItemEffects.Reset || listItemEffects.Increment || listItemEffects.Set)
            && std::ranges::find(names, listItem) == names.end())
        {
          names.push_back(listItem);
        }
        for (const auto &name : names)
        {
          auto effects = style.GetCounters().EffectsOn(name.View());
          if (name == listItem)
          {
            effects.Reset = effects.Reset ? effects.Reset : listItemEffects.Reset;
            effects.Increment = effects.Increment ? effects.Increment : listItemEffects.Increment;
            effects.Set = effects.Set ? effects.Set : listItemEffects.Set;
          }
          auto last = [&]() -> BoxTreeCounter *
          {
            for (auto it = counters.rbegin(); it != counters.rend(); ++it)
            {
              if (it->Name == name)
              {
                return &*it;
              }
            }
            return nullptr;
          };
          // A counter a previous sibling instantiated ends where a new one of the same name starts.
          auto instantiate = [&](int32 value)
          {
            if (auto *counter = last(); counter && counter->Origin != parent && counter->Origin
                                        && PreviousSiblingInstantiated(*counter, element, parent))
            {
              std::erase_if(counters, [&](const auto &other) { return &other == counter; });
            }
            counters.push_back({name, &element, value});
          };
          if (effects.Reset)
          {
            instantiate(*effects.Reset);
          }
          if (effects.Increment)
          {
            if (auto *counter = last())
            {
              counter->Value = SaturatedSum<int32>(counter->Value, *effects.Increment);
            }
            else
            {
              instantiate(*effects.Increment);
            }
          }
          if (effects.Set)
          {
            if (auto *counter = last())
            {
              counter->Value = *effects.Set;
            }
            else
            {
              instantiate(*effects.Set);
            }
          }
        }
        // One that only has those around it passes them on as they are, so its siblings look past it if it's
        // taken from the last box tree. What shows a counter counts where it does.
        if (!names.empty())
        {
          ++UnreusableBoxes;
        }
        CounterSets.insert_or_assign(&element, krys::move(counters));
        LastCounterElement = &element;
      }

      /// @brief Ends @p element's subtree for counters: past one with style containment, the counters are as
      /// it left them.
      void EndCounterScope(const Element &element) noexcept
      {
        if (CounterSets.contains(&element) && AppliesStyleContainment(element))
        {
          LastCounterElement = &element;
        }
      }

      /// @brief Whether @p element has style containment, once it generates a box.
      KRYS_NODISCARD static bool AppliesStyleContainment(const Element &element) noexcept
      {
        const auto *style = BoxTreeStyleOf(element);
        return style && style->Display() != css::computed::Display::None
               && css::used::ShouldApplyStyleContainment(*style, element);
      }

      /// @brief Whether @p counter was instantiated by a previous sibling of @p element, whose parent is
      /// @p parent.
      KRYS_NODISCARD static bool PreviousSiblingInstantiated(const BoxTreeCounter &counter,
                                                             const Element &element,
                                                             const Element *parent) noexcept
      {
        const auto *origin = counter.Origin;
        auto *originPseudo = DynamicDowncast<PseudoElement>(*origin);
        const Element *originParent = originPseudo ? originPseudo->HostElement() : origin->ParentElement();
        return origin != &element && originParent == parent;
      }

      /// @brief The previous sibling of @p element, whose parent is @p parent, that has a counters set: a
      /// `::before` pseudo-element comes first among its host's children, and `::after` last.
      KRYS_NODISCARD const Element *PreviousCounterSibling(const Element &element,
                                                           const Element *parent) const noexcept
      {
        if (CounterSets.empty())
        {
          return nullptr;
        }
        auto hasSet = [&](const Element *candidate)
        {
          return candidate && CounterSets.contains(candidate);
        };
        const Element *before = parent ? parent->BeforePseudoElement() : nullptr;
        if (auto *pseudoElement = DynamicDowncast<PseudoElement>(element))
        {
          if (pseudoElement->GetPseudoElementType() == css::PseudoElementType::Before || !parent)
          {
            return nullptr;
          }
          for (const Element *child = parent->LastElementChild().get(); child;
               child = child->PreviousElementSibling().get())
          {
            if (hasSet(child))
            {
              return child;
            }
          }
          return hasSet(before) ? before : nullptr;
        }
        for (const Element *sibling = element.PreviousElementSibling().get(); sibling;
             sibling = sibling->PreviousElementSibling().get())
        {
          if (hasSet(sibling))
          {
            return sibling;
          }
        }
        return hasSet(before) ? before : nullptr;
      }

      /// @brief The effects HTML's lists have on the `list-item` counter, which the render tree gives them: a
      /// list item increments it, by -1 in a reversed `ol`; an `ol` resets it to one step before its start;
      /// and a `ul` or `menu` resets it to 0.
      KRYS_NODISCARD static css::computed::CounterEffects
        ListItemCounterEffects(const Element &element, const css::ComputedStyle &style) noexcept
      {
        if (style.Display() == css::computed::Display::ListItem)
        {
          auto *owner = BoxTreeListOwner(element);
          auto *htmlOwner = owner ? DynamicDowncast<HTMLElement>(*owner) : nullptr;
          auto *orderedList = htmlOwner ? DynamicDowncast<HTMLOListElement>(*htmlOwner) : nullptr;
          return {.Reset = null, .Increment = orderedList && orderedList->IsReversed() ? -1 : 1, .Set = null};
        }
        auto *htmlElement = DynamicDowncast<HTMLElement>(element);
        if (auto *list = htmlElement ? DynamicDowncast<HTMLOListElement>(*htmlElement) : nullptr)
        {
          return {.Reset = list->StartValue(), .Increment = list->IsReversed() ? 1 : -1, .Set = null};
        }
        if (htmlElement && (Is<HTMLUListElement>(*htmlElement) || Is<HTMLMenuElement>(*htmlElement)))
        {
          return {.Reset = 0, .Increment = null, .Set = null};
        }
        return {};
      }

      /// @brief The text a `counter()` or `counters()` in the content of @p pseudoElement, styled by @p
      /// style, shows: its innermost counter of that name in its counter style, or for `counters()` all of
      /// them from the outermost, joined by its separator; a counter it has none of is 0.
      /// @see https://drafts.csswg.org/css-lists-3/#counter-functions
      KRYS_NODISCARD utf8_string CounterText(const css::computed::Content::Counter &counter,
                                             const css::ComputedStyle &style,
                                             const Element &pseudoElement) noexcept
      {
        ++UnreusableBoxes;
        auto values = List<int32> {};
        if (auto it = CounterSets.find(&pseudoElement); it != CounterSets.end())
        {
          for (const auto &own : it->second)
          {
            if (own.Name == counter.Identifier)
            {
              values.push_back(own.Value);
            }
          }
        }
        if (values.empty())
        {
          values.push_back(0);
        }
        auto counterStyle = css::ResolvedCounterStyleFor(pseudoElement, counter.Style.Identifier.Value);
        if (counter.Separator.View().empty())
        {
          return utf8_string(counterStyle->Text(values.back(), style.GetWritingMode()));
        }
        StringBuilder text;
        for (size_t index = 0; index < values.size(); ++index)
        {
          if (index)
          {
            text.Append(counter.Separator.View());
          }
          text.Append(counterStyle->Text(values[index], style.GetWritingMode()));
        }
        return krys::move(text).ToString();
      }

      /// @brief An anonymous inline box holding the text of a quote of type @p type, as a pseudo-element's
      /// content styled from @p pseudoStyle: an open quote shows its depth's and nests the next a level
      /// deeper, and a close quote ends a level and shows its quote, or nothing outside any; `no-open-quote`
      /// and `no-close-quote` nest and end levels showing nothing.
      /// @see https://drafts.csswg.org/css-content-3/#quote-values
      KRYS_NODISCARD UniquePtr<Box> CreateQuoteBox(css::computed::QuoteType type,
                                                   const css::ComputedStyle &pseudoStyle) noexcept
      {
        auto box = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
          CreateStyleInheritingFromPseudoStyle(pseudoStyle));
        auto isOpen =
          type == css::computed::QuoteType::OpenQuote || type == css::computed::QuoteType::NoOpenQuote;
        ++UnreusableBoxes;
        auto depth = QuoteDepth;
        if (isOpen)
        {
          ++QuoteDepth;
        }
        else
        {
          depth = --QuoteDepth;
          QuoteDepth = std::max(QuoteDepth, 0);
        }
        if (auto text = CreateTextBox(utf8_stringview(QuoteText(box->Style(), type, depth)), box->Style()))
        {
          box->AppendChild(krys::move(text));
        }
        return box;
      }

      /// @brief What a box showing a `content` image shows, and its natural size.
      struct ContentImage
      {
        ElementBox::ReplacedAttributes Attributes;

        /// @brief The image, if it's drawn for the size it's shown at.
        const StyleImage *Generated {nullptr};

        /// @brief What's shown instead of one that isn't there.
        Maybe<MissingImageContent> Missing;
      };

      /// @brief What a box styled @p style whose `content` is @p image shows, or its @p altText.
      KRYS_NODISCARD static ContentImage ContentImageOf(StyleImage &image, const css::ComputedStyle &style,
                                                        const Maybe<CSSOMString> &altText) noexcept
      {
        auto content = ContentImage {};
        auto &naturalSize = content.Attributes.IntrinsicSize;
        auto *cachedImage = image.GetCachedImage();
        if (image.ErrorOccurred())
        {
          content.Missing = MissingImageContent {.AltText = altText ? utf8_string(*altText) : utf8_string {},
                                                 .ShowsBrokenImage = true,
                                                 .Ratio = 1.f};
          naturalSize = MissingImageSize(content.Missing->AltText, true, style);
        }
        else if (image.IsGeneratedImage())
        {
          // With no natural size, such as a gradient, it takes the default object size, 300 by 150.
          // @see https://drafts.csswg.org/css-images-3/#default-sizing
          naturalSize = image.ImageHasNaturalDimensions()
                          ? LayoutSize(image.ImageSize(nullptr, style.UsedZoom(), ImageOrientationOf(style)))
                          : LayoutSize(300, 150);
          content.Generated = &image;
        }
        else if (cachedImage && cachedImage->HasImage())
        {
          content.Attributes.Image = ShareRefPtr(cachedImage->GetImage());
          content.Attributes.ImageUrl = image.Url().Resolved;
          if (auto *svgImage = DynamicDowncast<SVGImage>(*content.Attributes.Image))
          {
            SetNaturalDimensions(content.Attributes,
                                 svgImage->NaturalDimensionsFor(content.Attributes.ImageUrl)
                                   .ScaledBy(1 / image.ImageScaleFactor()),
                                 style.UsedZoom());
          }
          else
          {
            naturalSize = LayoutSize(image.ImageSize(nullptr, style.UsedZoom(), ImageOrientationOf(style)));
          }
        }
        else
        {
          content.Missing = MissingImageContent {.AltText = altText ? utf8_string(*altText) : utf8_string {}};
        }
        return content;
      }

      /// @brief Has @p box show @p content.
      void SetContentImage(const Box &box, ContentImage content) noexcept
      {
        if (content.Missing)
        {
          MissingImages.insert_or_assign(&box, krys::move(*content.Missing));
        }
        if (content.Generated)
        {
          GeneratedImages.insert_or_assign(&box, content.Generated);
          ++UnreusableBoxes;
        }
      }

      /// @brief An image box showing @p image, as a pseudo-element's content, styled from @p pseudoStyle.
      KRYS_NODISCARD UniquePtr<Box> CreateGeneratedImageBox(StyleImage &image,
                                                            const css::ComputedStyle &pseudoStyle,
                                                            const Maybe<CSSOMString> &altText) noexcept
      {
        auto style = CreateStyleInheritingFromPseudoStyle(pseudoStyle);
        auto content = ContentImageOf(image, style, altText);
        auto box =
          CreateUnique<ElementBox>(Box::ElementAttributes {Box::NodeType::Image, Box::AnonymousBox::Yes},
                                   krys::move(content.Attributes), krys::move(style));
        StartBox(*box);
        SetContentImage(*box, krys::move(content));
        return box;
      }

      /// @brief The image that the `content` of an element styled @p style replaces it with, if it's one.
      /// @see https://drafts.csswg.org/css-content-3/#valdef-content-content-replacement
      KRYS_NODISCARD static StyleImage *ContentReplacementImage(const css::ComputedStyle &style) noexcept
      {
        const auto *data = style.Content().TryData();
        const auto *image = data && data->List.size() == 1
                              ? std::get_if<css::computed::Content::Image>(&data->List.front())
                              : nullptr;
        return image ? ShownStyleImage(image->Value.Value.get()) : nullptr;
      }

      /// @brief The box of @p element, styled @p style, whose `content` replaces it with @p image.
      KRYS_NODISCARD UniquePtr<Box> CreateContentImageBox(Element &element, StyleImage &image,
                                                          const css::ComputedStyle &style) noexcept
      {
        auto boxStyle = ReplacedBoxStyle(style);
        if (!boxStyle)
        {
          return nullptr;
        }
        auto content = ContentImageOf(image, style, style.Content().TryData()->AltText);
        auto box = CreateReplacedBox(element, Box::NodeType::Image, krys::move(content.Attributes), style,
                                     krys::move(*boxStyle));
        SetContentImage(*box, krys::move(content));
        return box;
      }

      /// @brief Appends the boxes @p parent's children generate. A block container holds either block-level
      /// boxes or inline-level content, so if there are both, each run of inline-level content is wrapped in
      /// an anonymous block box, and runs of collapsible white space are dropped.
      /// @see https://www.w3.org/TR/CSS2/visuren.html#anonymous-block-level
      void AppendBlockContainerChildren(ElementBox &parentBox, Element &parent) noexcept
      {
        AppendBlockContainerBoxes(
          parentBox, WrapTablePartsInAnonymousTables(parentBox, CreateChildBoxes(parent, parentBox),
                                                     css::computed::Display::Table));
      }

      /// @brief Appends the flex or grid items @p parent's children generate: each in-flow child, its display
      /// blockified, and each run of text between them in an anonymous block, unless it's all white
      /// space. Absolutely positioned children stay children of the container, between the runs.
      /// @see https://drafts.csswg.org/css-flexbox-1/#flex-items
      /// @see https://drafts.csswg.org/css-grid-2/#grid-items
      void AppendFlexOrGridContainerChildren(ElementBox &parentBox, Element &parent) noexcept
      {
        AppendBoxesWrappingInlineRuns(parentBox, CreateChildBoxes(parent, parentBox));
        const auto &style = parentBox.Style();
        HasSubgrids = HasSubgrids || style.GridTemplateList(css::GridTrackSizingDirection::Columns).Subgrid
                      || style.GridTemplateList(css::GridTrackSizingDirection::Rows).Subgrid;
        if (HasSubgrids)
        {
          ++UnreusableBoxes;
        }
      }

      /// @brief Resets the sizes of the subgrids under @p parent, once they're in the tree: whether one is a
      /// subgrid depends on the boxes around it.
      static void ResetSubgridSizesUnder(ElementBox &parent) noexcept
      {
        for (auto *child = parent.FirstChild(); child; child = child->NextSibling())
        {
          if (auto *box = DynamicDowncast<ElementBox>(const_cast<Box &>(*child)))
          {
            ResetSubgridSizes(*box);
            ResetSubgridSizesUnder(*box);
          }
        }
      }

      /// @brief Makes @p item's sizes auto along the axes it's a subgrid in, if any: it always stretches over
      /// its parent's tracks there.
      /// @see https://drafts.csswg.org/css-grid-2/#subgrid-box-alignment
      static void ResetSubgridSizes(ElementBox &item) noexcept
      {
        auto columns = IsGridSubgrid(item, css::GridTrackSizingDirection::Columns);
        auto rows = IsGridSubgrid(item, css::GridTrackSizingDirection::Rows);
        if (!columns && !rows)
        {
          return;
        }
        auto style = css::ComputedStyle::Clone(item.Style());
        auto isHorizontal = style.GetWritingMode().IsHorizontal();
        if (isHorizontal ? columns : rows)
        {
          style.SetWidth(css::keywords::Auto {});
          style.SetMinWidth(css::keywords::Auto {});
          style.SetMaxWidth(css::keywords::None {});
        }
        if (isHorizontal ? rows : columns)
        {
          style.SetHeight(css::keywords::Auto {});
          style.SetMinHeight(css::keywords::Auto {});
          style.SetMaxHeight(css::keywords::None {});
        }
        item.UpdateStyle(krys::move(style), nullptr);
      }

      /// @brief Deletes @p box, which the tree leaves out, and forgets it and what's in it: another box may
      /// be made at its address.
      void Drop(UniquePtr<Box> box) noexcept
      {
        Forget(*box);
      }

      void Forget(const Box &box) noexcept
      {
        if (const auto *element = DynamicDowncast<ElementBox>(box))
        {
          if (const auto *content = element->ReplacedContent())
          {
            Forget(*content);
          }
          for (const auto *child = element->FirstChild(); child; child = child->NextSibling())
          {
            Forget(*child);
          }
        }
        UntransformedTexts.erase(&box);
        LastCharacters.erase(&box);
        StandIns.erase(&box);
      }

      void DropAll(BoxList &boxes) noexcept
      {
        for (auto &box : boxes)
        {
          Drop(krys::move(box));
        }
        boxes.clear();
      }

      /// @brief Appends @p boxes to @p parentBox, each run of inline-level ones in an anonymous block, unless
      /// it's all white space, preserved or not (but in MathML, only if it collapses).
      void AppendBoxesWrappingInlineRuns(ElementBox &parentBox, BoxList boxes) noexcept
      {
        UniquePtr<ElementBox> anonymousBlock;
        auto isMath = parentBox.IsMathBox();
        auto anonymousBlockHasContent = false;
        auto endRun = [&]
        {
          if (anonymousBlock && anonymousBlockHasContent)
          {
            parentBox.AppendChild(krys::move(anonymousBlock));
          }
          else if (anonymousBlock)
          {
            Drop(krys::move(anonymousBlock));
          }
          anonymousBlock = nullptr;
          anonymousBlockHasContent = false;
        };
        for (auto &box : boxes)
        {
          if (box->IsBlockLevelBox() || !box->IsInFlow())
          {
            endRun();
            parentBox.AppendChild(krys::move(box));
            continue;
          }
          if (!anonymousBlock)
          {
            anonymousBlock = CreateUnique<ElementBox>(
              Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
              CreateAnonymousStyleWithDisplay(parentBox.Style(), css::computed::Display::Block));
          }
          auto *text = DynamicDowncast<InlineTextBox>(*box);
          if (!text
              || !(isMath ? IsCollapsibleWhiteSpace(text->Content(), text->Style())
                          : IsOnlyWhiteSpace(text->Content())))
          {
            anonymousBlockHasContent = true;
          }
          anonymousBlock->AppendChild(krys::move(box));
        }
        endRun();
      }

      /// @brief Appends the block that holds @p button's content, if it has any: an `input`'s text, or
      /// @p element's children. It fills the button's width and is centred in its height, or starts at its
      /// top if it's higher.
      /// @see https://html.spec.whatwg.org/multipage/rendering.html#button-layout
      void AppendButtonChildren(ElementBox &button, Element &element) noexcept
      {
        BoxList children;
        if (const auto *input = DynamicDowncast<HTMLInputElement>(Downcast<HTMLElement>(element)))
        {
          if (auto text = CreateTextBox(utf8_stringview(input->ValueWithDefault()), button.Style()))
          {
            children.push_back(krys::move(text));
          }
        }
        else
        {
          children = CreateChildBoxes(element, button);
        }
        if (children.empty())
        {
          return;
        }
        auto style = CreateAnonymousStyleWithDisplay(button.Style(), css::computed::Display::Block);
        style.SetFlexGrow(css::computed::FlexGrow {1.f});
        style.SetLogicalMinWidth(css::computed::MinimumSize::Fixed {0});
        style.SetMarginBefore(css::keywords::Auto {});
        style.SetMarginAfter(css::keywords::Auto {});
        style.SetTextBoxTrim(button.Style().TextBoxTrim());
        auto content = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes}, krys::move(style));
        AppendBlockContainerBoxes(*content, WrapTablePartsInAnonymousTables(*content, krys::move(children),
                                                                            css::computed::Display::Table));
        button.AppendChild(krys::move(content));
      }

      /// @brief Appends the block that holds the text @p select, a drop-down menu, shows, to @p menu, its
      /// box.
      void AppendMenuListChildren(ElementBox &menu, const HTMLSelectElement &select) noexcept
      {
        auto text = MenuListText(select);
        auto style = CreateAnonymousStyleWithDisplay(menu.Style(), css::computed::Display::Block);
        AdjustMenuListContentStyle(select, menu.Style(), text, style);
        auto content = CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes}, krys::move(style));
        content->AppendChild(CreateTextBox(utf8_stringview(text), content->Style()));
        menu.AppendChild(krys::move(content));
      }

      /// @brief @p children, with each run of table parts outside a table (and the collapsible white space
      /// between them) wrapped in an anonymous table, or an inline table in an inline box.
      /// @see https://www.w3.org/TR/CSS2/tables.html#anonymous-boxes
      KRYS_NODISCARD BoxList WrapTablePartsInAnonymousTables(const ElementBox &parentBox, BoxList children,
                                                             css::computed::Display tableDisplay) noexcept
      {
        if (std::ranges::none_of(children,
                                 [](const auto &box) { return TablePartOf(*box) != BoxTreeTablePart::None; }))
        {
          return children;
        }
        BoxList boxes;
        BoxList parts;
        BoxList whiteSpace;
        auto appendTable = [&]
        {
          if (!parts.empty())
          {
            auto table = CreateAnonymousTableBox(parentBox, tableDisplay);
            AppendTableBoxes(*table, krys::move(parts));
            boxes.push_back(krys::move(table));
            parts.clear();
          }
          for (auto &box : whiteSpace)
          {
            boxes.push_back(krys::move(box));
          }
          whiteSpace.clear();
        };
        for (auto &box : children)
        {
          if (TablePartOf(*box) != BoxTreeTablePart::None)
          {
            // White space between table parts is dropped.
            DropAll(whiteSpace);
            parts.push_back(krys::move(box));
            continue;
          }
          if (!parts.empty() && IsCollapsibleWhiteSpaceBox(*box))
          {
            whiteSpace.push_back(krys::move(box));
            continue;
          }
          appendTable();
          boxes.push_back(krys::move(box));
        }
        appendTable();
        return boxes;
      }

      /// @brief The boxes @p parent's children generate, in @p parentBox. An element with `display: contents`
      /// generates none of its own: its children's go in its place.
      /// @see https://drafts.csswg.org/css-display-3/#valdef-display-contents
      KRYS_NODISCARD BoxList CreateChildBoxes(Element &parent, const ElementBox &parentBox) noexcept
      {
        BoxList children;
        AppendChildBoxes(parent, parentBox.Style(), children);
        return children;
      }

      /// @brief Appends the boxes @p parent's children generate to @p children, their text styled from
      /// @p parentStyle. In an element with `display: contents` (@p isContents), each text is wrapped in an
      /// anonymous inline box with its style, as the render tree wraps it.
      void AppendChildBoxes(Element &parent, const css::ComputedStyle &parentStyle, BoxList &children,
                            bool isContents = false) noexcept
      {
        if (Is<PseudoElement>(parent))
        {
          AppendGeneratedContentBoxes(parent, parentStyle, children);
          return;
        }
        if (Is<HTMLOptionElement>(parent))
        {
          AppendSelectPartBox(parent, css::PseudoElementType::Checkmark, children);
        }
        AppendPseudoElementBox(parent, css::PseudoElementType::Before, parentStyle, children);
        // Its children in the composed tree: a shadow host's shadow tree's, with the nodes assigned to its
        // slots in their place.
        // @see https://drafts.csswg.org/css-scoping-1/#flattening
        for (auto &childNode : dom::ComposedTreeChildren(parent))
        {
          auto *child = &childNode;
          // Of MathML, only tokens show text, and only MathML is laid out in the others. SVG elements hold
          // only the SVG that may be in them.
          if ((Is<MathMLElement>(parent) || Is<SVGElement>(parent))
              && !parent.ChildShouldCreateRenderer(*child))
          {
            continue;
          }
          const auto unreusableBoxes = UnreusableBoxes;
          const auto characterChanges = CharacterChanges;
          if (auto *element = DynamicDowncast<Element>(*child))
          {
            if (StandsInFor)
            {
              const auto *box = StandsInFor->BoxOf(*element);
              if (box && !element->IsInTopLayer())
              {
                children.push_back(CreateStandIn(*element, *box));
              }
              if (box || element->IsInTopLayer())
              {
                continue;
              }
            }
            if (auto previous = TakePreviousBox(*element))
            {
              children.push_back(krys::move(previous));
              continue;
            }
            const auto *style = element->ExistingComputedStyle();
            if (style && style->Display() != css::computed::Display::None)
            {
              NotePseudoElements(*style);
              InstantiateCounters(*element, *style);
            }
            if (style && style->Display() == css::computed::Display::Contents)
            {
              AppendChildBoxes(*element, *style, children, true);
              EndCounterScope(*element);
              continue;
            }
          }
          auto box = CreateBox(*child, parentStyle);
          if (auto *element = DynamicDowncast<Element>(*child))
          {
            EndCounterScope(*element);
            if (box)
            {
              AllowReuse(*box, *element, unreusableBoxes, characterChanges);
            }
            if (box && element->IsInTopLayer() && box->IsOutOfFlowPositioned())
            {
              TopLayerBoxes.insert_or_assign(element, krys::move(box));
              ++UnreusableBoxes;
              continue;
            }
          }
          if (!box)
          {
            continue;
          }
          // White space that collapses away isn't wrapped, so it still does.
          if (isContents && Is<InlineTextBox>(*box) && !IsCollapsibleWhiteSpaceBox(*box))
          {
            auto wrapper = CreateUnique<ElementBox>(
              Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
              CreateAnonymousStyleWithDisplay(parentStyle, css::computed::Display::Inline));
            // It inherits from the element on a first line too, not from the box it's in.
            if (const auto *firstLineStyle = parentStyle.GetCachedPseudoStyle(
                  css::PseudoElementIdentifier {css::PseudoElementType::FirstLine}))
            {
              wrapper->SetFirstLineStyle(CreateUnique<css::ComputedStyle>(
                CreateAnonymousStyleWithDisplay(*firstLineStyle, css::computed::Display::Inline)));
            }
            wrapper->AppendChild(krys::move(box));
            box = krys::move(wrapper);
          }
          children.push_back(krys::move(box));
        }
        AppendPseudoElementBox(parent, css::PseudoElementType::After, parentStyle, children);
        if (Is<HTMLSelectElement>(parent))
        {
          AppendSelectPartBox(parent, css::PseudoElementType::PickerIcon, children);
        }
      }

      /// @brief Appends the block @p host's `::picker-icon` or `::checkmark` (@p type) generates for its
      /// content to @p children. Only a select with a base appearance, and the options in it, get here.
      /// @see https://drafts.csswg.org/css-forms-1/#picker-icon
      void AppendSelectPartBox(const Element &host, css::PseudoElementType type, BoxList &children) noexcept
      {
        const auto *hostStyle = host.ExistingComputedStyle();
        const auto *style =
          hostStyle ? hostStyle->GetCachedPseudoStyle(css::PseudoElementIdentifier {type}) : nullptr;
        if (!style || style->Display() == css::computed::Display::None || !style->Content().IsData())
        {
          return;
        }
        auto box = CreateUnique<ElementBox>(Box::ElementAttributes {Box::NodeType::GenericElement},
                                            css::ComputedStyle::Clone(*style));
        BoxList content;
        AppendGeneratedContentBoxes(host, box->Style(), content);
        for (auto &child : content)
        {
          box->AppendChild(krys::move(child));
        }
        children.push_back(krys::move(box));
      }

      /// @brief Appends a table's children to @p table: its row groups, captions, column groups and columns,
      /// with runs of other children in anonymous row groups, leaving out white space between them.
      /// @see https://www.w3.org/TR/CSS2/tables.html#anonymous-boxes
      void AppendTableChildren(ElementBox &table, Element &element) noexcept
      {
        AppendTableBoxes(table, CreateChildBoxes(element, table));
      }

      /// @brief Appends @p children to @p table, as AppendTableChildren does.
      void AppendTableBoxes(ElementBox &table, BoxList children) noexcept
      {
        BoxList run;
        auto appendRun = [&]
        {
          if (run.empty())
          {
            return;
          }
          auto rowGroup = CreateAnonymousTableBox(table, css::computed::Display::TableRowGroup);
          AppendTableRowGroupChildren(*rowGroup, krys::move(run));
          table.AppendChild(krys::move(rowGroup));
          run.clear();
        };
        for (auto &box : children)
        {
          if (IsCollapsibleWhiteSpaceBox(*box))
          {
            Drop(krys::move(box));
            continue;
          }
          if (auto part = TablePartOf(*box);
              part == BoxTreeTablePart::RowGroup || part == BoxTreeTablePart::Caption
              || part == BoxTreeTablePart::ColumnGroup || part == BoxTreeTablePart::Column)
          {
            appendRun();
            table.AppendChild(krys::move(box));
            continue;
          }
          run.push_back(krys::move(box));
        }
        appendRun();
      }

      /// @brief Appends @p children to the row group @p rowGroup: rows, with runs of other boxes in anonymous
      /// rows.
      void AppendTableRowGroupChildren(ElementBox &rowGroup, BoxList children) noexcept
      {
        BoxList run;
        auto appendRun = [&]
        {
          if (run.empty())
          {
            return;
          }
          auto row = CreateAnonymousTableBox(rowGroup, css::computed::Display::TableRow);
          AppendTableRowChildren(*row, krys::move(run));
          rowGroup.AppendChild(krys::move(row));
          run.clear();
        };
        for (auto &box : children)
        {
          if (IsCollapsibleWhiteSpaceBox(*box))
          {
            Drop(krys::move(box));
            continue;
          }
          // Anything else, row groups too, goes in an anonymous row, as the render tree has it.
          if (TablePartOf(*box) == BoxTreeTablePart::Row)
          {
            appendRun();
            rowGroup.AppendChild(krys::move(box));
            continue;
          }
          run.push_back(krys::move(box));
        }
        appendRun();
      }

      /// @brief Appends @p children to the row @p row: cells, with runs of other boxes in anonymous cells.
      void AppendTableRowChildren(ElementBox &row, BoxList children) noexcept
      {
        BoxList run;
        auto appendRun = [&]
        {
          if (std::ranges::all_of(run, [](const auto &box) { return IsCollapsibleWhiteSpaceBox(*box); }))
          {
            DropAll(run);
            return;
          }
          auto cell = CreateAnonymousTableBox(row, css::computed::Display::TableCell);
          AppendBlockContainerBoxes(
            *cell, WrapTablePartsInAnonymousTables(*cell, krys::move(run), css::computed::Display::Table));
          row.AppendChild(krys::move(cell));
          run.clear();
        };
        for (auto &box : children)
        {
          // Anything else, rows and row groups too, goes in an anonymous cell, where table parts get an
          // anonymous table, as the render tree has it.
          if (TablePartOf(*box) == BoxTreeTablePart::Cell)
          {
            appendRun();
            row.AppendChild(krys::move(box));
            continue;
          }
          run.push_back(krys::move(box));
        }
        appendRun();
      }

      KRYS_NODISCARD static UniquePtr<ElementBox>
        CreateAnonymousTableBox(const ElementBox &parent, css::computed::Display display) noexcept
      {
        return CreateUnique<ElementBox>(
          Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
          CreateAnonymousStyleWithDisplay(parent.Style(), display));
      }

      /// @brief Appends @p children to the block container @p parentBox, wrapping inline-level content
      /// next to block-level boxes in anonymous block boxes.
      void AppendBlockContainerBoxes(ElementBox &parentBox, BoxList children) noexcept
      {
        auto hasBlockLevelBox = std::ranges::any_of(children, [](const auto &box)
                                                    { return box->IsBlockLevelBox() && box->IsInFlow(); });
        auto hasInlineLevelBox =
          std::ranges::any_of(children, [](const auto &box) { return !box->IsBlockLevelBox(); });
        if (!hasBlockLevelBox || !hasInlineLevelBox)
        {
          for (auto &box : children)
          {
            parentBox.AppendChild(krys::move(box));
          }
          return;
        }

        // Floats and absolutely positioned boxes aren't in flow: one next to inline-level content (other than
        // collapsible white space) goes in its anonymous block, and otherwise it stays a sibling of the
        // block-level boxes.
        auto nextInFlowIsInlineLevel = [&](size_t index)
        {
          for (; index < children.size(); ++index)
          {
            const auto &box = *children[index];
            auto *text = DynamicDowncast<InlineTextBox>(box);
            if (box.IsInFlow() && !(text && IsCollapsibleWhiteSpace(text->Content(), text->Style())))
            {
              return !box.IsBlockLevelBox();
            }
          }
          return false;
        };
        UniquePtr<ElementBox> anonymousBlock;
        auto anonymousBlockHasContent = false;
        auto appendAnonymousBlock = [&]
        {
          if (anonymousBlock && anonymousBlockHasContent)
          {
            parentBox.AppendChild(krys::move(anonymousBlock));
          }
          else if (anonymousBlock)
          {
            Drop(krys::move(anonymousBlock));
          }
          anonymousBlock = nullptr;
          anonymousBlockHasContent = false;
        };
        for (size_t index = 0; index < children.size(); ++index)
        {
          auto &box = children[index];
          auto isOutOfFlow = !box->IsInFlow();
          if ((box->IsBlockLevelBox() && !isOutOfFlow)
              || (isOutOfFlow && !(anonymousBlock && anonymousBlockHasContent)
                  && !nextInFlowIsInlineLevel(index + 1)))
          {
            appendAnonymousBlock();
            parentBox.AppendChild(krys::move(box));
            continue;
          }
          if (!anonymousBlock)
          {
            anonymousBlock = CreateUnique<ElementBox>(
              Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
              CreateAnonymousStyleWithDisplay(parentBox.Style(), css::computed::Display::Block));
          }
          auto *text = DynamicDowncast<InlineTextBox>(*box);
          anonymousBlockHasContent |= !text || !IsCollapsibleWhiteSpace(text->Content(), text->Style());
          anonymousBlock->AppendChild(krys::move(box));
        }
        appendAnonymousBlock();
      }

      /// @brief Appends the boxes @p parent's children generate: block-level ones among them each take a
      /// line of their own in the inline content.
      void AppendInlineBoxChildren(ElementBox &parentBox, Element &parent) noexcept
      {
        auto children = WrapTablePartsInAnonymousTables(parentBox, CreateChildBoxes(parent, parentBox),
                                                        css::computed::Display::InlineTable);
        if (parentBox.Style().Display() == css::computed::Display::Ruby)
        {
          AppendRubyContainerChildren(parentBox, krys::move(children));
          return;
        }
        for (auto &box : children)
        {
          parentBox.AppendChild(krys::move(box));
        }
      }

      /// @brief Appends @p children to the ruby container @p ruby: its ruby bases and annotations, with what
      /// else is in it in the base before it, or in an anonymous base, and an empty anonymous base before an
      /// annotation that has none, as the render tree builds them.
      /// @see https://drafts.csswg.org/css-ruby-1/#anon-gen-anon-ruby
      void AppendRubyContainerChildren(ElementBox &ruby, BoxList children) noexcept
      {
        for (auto &box : children)
        {
          auto display = box->Style().Display();
          auto *last = ruby.LastChild();
          auto lastIsBase = last && last->Style().Display() == css::computed::Display::RubyBase;
          if (Is<ElementBox>(*box)
              && (display == css::computed::Display::RubyBase
                  || display == css::computed::Display::RubyAnnotation))
          {
            if (display == css::computed::Display::RubyAnnotation && !lastIsBase)
            {
              ruby.AppendChild(CreateUnique<ElementBox>(
                Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
                BoxTreeAnonymousRubyStyle(ruby.Style(), css::computed::Display::RubyBase)));
            }
            ruby.AppendChild(krys::move(box));
            continue;
          }
          if (!lastIsBase)
          {
            auto base = CreateUnique<ElementBox>(
              Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
              BoxTreeAnonymousRubyStyle(ruby.Style(), css::computed::Display::RubyBase));
            base->AppendChild(krys::move(box));
            ruby.AppendChild(krys::move(base));
            continue;
          }
          // The base is the ruby's last child, which the ruby only gives out as const.
          const_cast<ElementBox &>(Downcast<ElementBox>(*last)).AppendChild(krys::move(box));
        }
      }

      /// @brief Appends the boxes @p parent's children generate to the block-level ruby container @p block:
      /// ruby containers as they are, and each run of what else is in it in an anonymous ruby container, as
      /// the render tree builds them (but in order; KNOWN-ISSUES.md).
      void AppendRubyBlockChildren(ElementBox &block, Element &parent) noexcept
      {
        ElementBox *ruby = nullptr;
        for (auto &box : CreateChildBoxes(parent, block))
        {
          if (Is<ElementBox>(*box) && box->Style().Display() == css::computed::Display::Ruby)
          {
            block.AppendChild(krys::move(box));
            ruby = nullptr;
            continue;
          }
          if (!ruby)
          {
            auto anonymousRuby = CreateUnique<ElementBox>(
              Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
              BoxTreeAnonymousRubyStyle(block.Style(), css::computed::Display::Ruby));
            ruby = anonymousRuby.get();
            block.AppendChild(krys::move(anonymousRuby));
          }
          BoxList one;
          one.push_back(krys::move(box));
          AppendRubyContainerChildren(*ruby, krys::move(one));
        }
      }
    };
  }

  BoxTree::BoxTree(Document &document, UniquePtr<InitialContainingBlock> root) noexcept
      : _document(ShareRef(document)), _root(krys::move(root))
  {
  }

  BoxTree::BoxTree(BoxTree &&) noexcept = default;

  BoxTree &BoxTree::operator=(BoxTree &&) noexcept = default;

  BoxTree::~BoxTree() noexcept = default;

  namespace
  {
    /// @brief The style that @p box, in @p parent, takes on its block container's first formatted line, or
    /// null if that's its own: a block container with a `::first-line` takes that one's, and inline boxes and
    /// the first block in the flow (if @p isFirstInFlow says it's that) inherit from what their parent takes.
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-formatted-line
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-line-inheritance
    KRYS_NODISCARD UniquePtr<css::ComputedStyle> BoxTreeFirstLineStyle(const BoxTree &tree,
                                                                       const ElementBox &parent,
                                                                       const Box &box,
                                                                       bool isFirstInFlow) noexcept
    {
      const auto *element = box.IsAnonymous() ? nullptr : tree.GeneratingElement(box);
      const auto *elementStyle = element ? element->ExistingComputedStyle() : nullptr;
      const auto *style = elementStyle ? elementStyle->GetCachedPseudoStyle(
                                           css::PseudoElementIdentifier {css::PseudoElementType::FirstLine})
                                       : nullptr;
      // A list marker keeps its style, as in Chrome (the specification leaves it open), and so does a first
      // letter, whose style inherits from the first line's.
      if (box.IsListMarkerBox() || box.Style().GetPseudoElementType() == css::PseudoElementType::FirstLetter)
      {
        return nullptr;
      }
      if (style && elementStyle->HasPseudoStyle(css::PseudoElementType::FirstLine) && box.IsBlockContainer())
      {
        return css::ComputedStyle::ClonePtr(*style);
      }
      const auto &parentStyle = parent.FirstLineStyle();
      if (&parentStyle == &parent.Style())
      {
        return nullptr;
      }
      if (box.IsInlineBox())
      {
        if (style)
        {
          return css::ComputedStyle::ClonePtr(*style);
        }
        if (!box.IsAnonymous())
        {
          return nullptr;
        }
        // One around the text of an element with `display: contents` has its style from it.
        return &box.FirstLineStyle() != &box.Style()
                 ? css::ComputedStyle::ClonePtr(box.FirstLineStyle())
                 : CreateUnique<css::ComputedStyle>(
                     BoxTreeAnonymousRubyStyle(parentStyle, box.Style().Display()));
      }
      if (!isFirstInFlow || !box.IsBlockLevelBox() || !box.IsBlockContainer())
      {
        return nullptr;
      }
      return style || box.IsAnonymous() ? css::ComputedStyle::ClonePtr(style ? *style : parentStyle)
                                        : nullptr;
    }

    /// @brief Has @p text, which was @p content before `text-transform` and follows @p previousCharacter,
    /// show what @p firstLineStyle makes of that on its block container's first line, if that's something
    /// else.
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-line-styling
    void TransformBoxTreeFirstLineText(InlineTextBox &text, const css::ComputedStyle &firstLineStyle,
                                       const utf8_string &content, utf8_stringview previousCharacter) noexcept
    {
      const auto &style = text.Style();
      if (firstLineStyle.TextTransform() == style.TextTransform()
          || style.TextSecurity() != css::computed::TextSecurity::None)
      {
        return;
      }
      auto source = TransformWhiteSpace(style, content);
      auto transformed = ApplyTextTransform(firstLineStyle, source, previousCharacter);
      if (transformed == text.Content())
      {
        return;
      }
      List<InlineTextBox::FirstLineOffset> offsets;
      auto isAscii = [](char8 character)
      {
        return character < 0x80;
      };
      if (!std::ranges::all_of(source, isAscii) || !std::ranges::all_of(transformed, isAscii))
      {
        auto offset = InlineTextBox::FirstLineOffset {};
        auto previous = utf8_string(previousCharacter);
        for (size_t start = 0; start < source.size();)
        {
          auto end = start + 1;
          while (end < source.size() && (source[end] & 0xC0) == 0x80)
          {
            ++end;
          }
          offsets.push_back(offset);
          auto character = source.substr(start, end - start);
          offset.InFirstLine += ApplyTextTransform(firstLineStyle, character, previous).size();
          offset.InContent += ApplyTextTransform(style, character, previous).size();
          previous = krys::move(character);
          start = end;
        }
        offsets.push_back({transformed.size(), text.Content().size()});
      }
      auto characteristics = TextContentCharacteristics(transformed, style);
      if (!TextUtil::CanUseSimplifiedTextMeasuring(
            transformed, style.GetFontCascade(),
            css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()), &firstLineStyle))
      {
        characteristics.Remove(InlineTextBox::ContentCharacteristic::CanUseSimplifiedContentMeasuring);
      }
      text.SetFirstLineText(CreateUnique<InlineTextBox>(krys::move(transformed), text.IsCombined(),
                                                        characteristics, css::ComputedStyle::Clone(style),
                                                        css::ComputedStyle::ClonePtr(firstLineStyle)),
                            krys::move(offsets));
    }

    /// @brief Gives the boxes in @p parent the styles their content takes on their block containers' first
    /// formatted lines, text its parent's.
    /// @see https://drafts.csswg.org/css-pseudo-4/#first-line-pseudo
    /// @param texts What texts were before `text-transform`, or null for them to keep theirs.
    /// @param[in,out] previousCharacter The one before the content, as `capitalize` has it.
    void AssignBoxTreeFirstLineStyles(const BoxTree &tree, ElementBox &parent,
                                      const HashMap<const Box *, utf8_string> *texts,
                                      utf8_string &previousCharacter) noexcept
    {
      auto isFirstInFlow = true;
      for (auto *child = parent.FirstChild(); child; child = child->NextSibling())
      {
        auto &box = const_cast<Box &>(*child);
        auto firstLineStyle = UniquePtr<css::ComputedStyle> {};
        if (auto *text = DynamicDowncast<InlineTextBox>(box))
        {
          if (&parent.FirstLineStyle() != &parent.Style())
          {
            firstLineStyle = css::ComputedStyle::ClonePtr(parent.FirstLineStyle());
            // Its content is measured the simplified way only if its first-line style lets it be too.
            const auto &style = text->Style();
            if (text->CanUseSimplifiedContentMeasuring()
                && !TextUtil::CanUseSimplifiedTextMeasuring(
                  text->Content(), style.GetFontCascade(),
                  css::computed::CollapsesWhiteSpace(style.WhiteSpaceCollapse()), firstLineStyle.get()))
            {
              auto characteristics = TextContentCharacteristics(text->Content(), style);
              characteristics.Remove(InlineTextBox::ContentCharacteristic::CanUseSimplifiedContentMeasuring);
              const_cast<InlineTextBox *>(text)->SetContentCharacteristic(characteristics);
            }
            if (texts)
            {
              auto untransformed = texts->find(text);
              const auto *node = DynamicDowncast<web::Text>(tree.GeneratingNode(*text));
              TransformBoxTreeFirstLineText(
                *text, *firstLineStyle,
                untransformed != texts->end()
                  ? untransformed->second
                  : (node ? utf8_string(node->Data()).substr(tree.TextOffset(*text)) : text->Content()),
                previousCharacter);
            }
          }
          if (!text->Content().empty())
          {
            auto start = text->Content().size() - 1;
            while (start > 0 && (text->Content()[start] & 0xC0) == 0x80)
            {
              --start;
            }
            previousCharacter = text->Content().substr(start);
          }
        }
        else
        {
          firstLineStyle = BoxTreeFirstLineStyle(tree, parent, box, isFirstInFlow);
        }
        if (firstLineStyle)
        {
          ForbidReuse(box);
        }
        box.SetFirstLineStyle(krys::move(firstLineStyle));
        if (box.IsInFlow())
        {
          isFirstInFlow = false;
        }
        if (auto *element = DynamicDowncast<ElementBox>(box))
        {
          auto previousInElement = box.IsInlineBox() ? previousCharacter : utf8_string(u8" ");
          AssignBoxTreeFirstLineStyles(tree, *element, texts, previousInElement);
          if (box.IsInlineBox())
          {
            previousCharacter = krys::move(previousInElement);
          }
        }
      }
    }
  }

  namespace
  {
    /// @brief A box, and the style it's to have.
    struct RestyledBox
    {
      Box *Box;
      css::ComputedStyle Style;
    };

    /// @brief Whether anything in @p box may be placed elsewhere if it becomes a containing block, or no
    /// longer is one, for fixed boxes, or if @p isOnlyFixed isn't set for absolutely positioned ones too.
    KRYS_NODISCARD bool HoldsContainedBoxes(const Box &box, bool isOnlyFixed) noexcept
    {
      const auto *element = DynamicDowncast<ElementBox>(box);
      for (const auto *child = element ? element->FirstChild() : nullptr; child; child = child->NextSibling())
      {
        // What spans columns only does if nothing between is one.
        if (child->IsFixedPositioned() || (!isOnlyFixed && child->IsOutOfFlowPositioned())
            || child->Style().ColumnSpan() == css::computed::ColumnSpan::All
            || HoldsContainedBoxes(*child, isOnlyFixed))
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Whether the layout of @p box, which only needs repainting, holds for @p restyled, the same box
    /// in its new style: the layout has what these are made into, or what's in it may be placed from
    /// elsewhere.
    KRYS_NODISCARD bool KeepsLayout(const Box &box, const Box &restyled) noexcept
    {
      const auto &before = box.Style();
      const auto &after = restyled.Style();
      // Only what a `<filter>` does is worked out by layout.
      const auto hasFilterElement = [](const css::ComputedStyle &style)
      {
        return !css::ToFilterFunctions(style.Filter(), style);
      };
      if ((before.Filter() != after.Filter() && (hasFilterElement(before) || hasFilterElement(after)))
          || before.ClipPath() != after.ClipPath() || before.MaskLayers() != after.MaskLayers())
      {
        return false;
      }
      const auto containsOthers =
        box.IsContainingBlockForOutOfFlowPosition() != restyled.IsContainingBlockForOutOfFlowPosition();
      if ((containsOthers
           || box.IsContainingBlockForFixedPosition() != restyled.IsContainingBlockForFixedPosition())
          && HoldsContainedBoxes(box, !containsOthers))
      {
        return false;
      }
      // A table's collapsed borders are worked out from all of its parts', with their colours.
      return before.BorderCollapse() != css::computed::BorderCollapse::Collapse
             || (before.Color() == after.Color() && before.BorderTopColor() == after.BorderTopColor()
                 && before.BorderRightColor() == after.BorderRightColor()
                 && before.BorderBottomColor() == after.BorderBottomColor()
                 && before.BorderLeftColor() == after.BorderLeftColor());
    }

    /// @brief The marker of the list item @p item, which generated @p box or a box that @p box is in, if it's
    /// in @p box: first in one of the block containers BoxTreeMarkerParent finds, after those of any list
    /// items around it.
    KRYS_NODISCARD Box *FindListMarker(const BoxTree &tree, const Box &box, const Node &item) noexcept
    {
      const auto *element = DynamicDowncast<ElementBox>(box);
      const auto *child = element ? element->FirstChild() : nullptr;
      for (; child && child->IsListMarkerBox(); child = child->NextSibling())
      {
        if (tree.GeneratingNode(*child) == &item)
        {
          return const_cast<Box *>(child);
        }
      }
      for (; child; child = child->NextSibling())
      {
        if (child->IsBlockLevelBox() && child->IsInFlow() && !child->IsReplacedBox())
        {
          if (auto *marker = FindListMarker(tree, *child, item))
          {
            return marker;
          }
        }
      }
      return nullptr;
    }

    /// @brief The children of @p box but for list markers. Those of a block made only for a marker's line are
    /// in its place, and it's listed in @p restyled, as @p fresh, the same box made without it, would have
    /// it.
    KRYS_NODISCARD List<Box *> ChildrenBesidesMarkers(const ElementBox &box, const Box &fresh,
                                                      List<RestyledBox> &restyled) noexcept
    {
      List<Box *> children;
      for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        const auto *block = child->IsAnonymous() ? DynamicDowncast<ElementBox>(*child) : nullptr;
        const auto *first = block ? block->FirstChild() : nullptr;
        auto holdsMarkerAlone = first && first->IsListMarkerBox();
        for (const auto *inBlock = first; inBlock && holdsMarkerAlone; inBlock = inBlock->NextSibling())
        {
          holdsMarkerAlone = inBlock->IsListMarkerBox() || !inBlock->IsInFlow();
        }
        if (holdsMarkerAlone)
        {
          restyled.push_back({const_cast<Box *>(child),
                              CreateAnonymousStyleWithDisplay(fresh.Style(), css::computed::Display::Block)});
          for (; first; first = first->NextSibling())
          {
            if (!first->IsListMarkerBox())
            {
              children.push_back(const_cast<Box *>(first));
            }
          }
        }
        else if (!child->IsListMarkerBox())
        {
          children.push_back(const_cast<Box *>(child));
        }
      }
      return children;
    }

    /// @brief Lists @p box, in @p tree, and what's in it, with the styles of @p fresh, the same made again by
    /// @p builder, but for what stand-ins were made for.
    /// @return Whether they're the same but for their styles, and are laid out the same.
    KRYS_NODISCARD bool ListRestyledBoxes(const BoxTree &tree, Box &box, const BoxTreeBuilder &builder,
                                          const Box &fresh, List<RestyledBox> &restyled) noexcept
    {
      const auto *node = fresh.GeneratingNode();
      if (box.GeneratingNode() != node)
      {
        return false;
      }
      if (builder.StandIns.contains(&fresh))
      {
        return true;
      }
      if (box.GetNodeType() != fresh.GetNodeType() || box.IsAnonymous() != fresh.IsAnonymous()
          || box.IsInlineTextBox() != fresh.IsInlineTextBox() || &box.FirstLineStyle() != &box.Style()
          || !KeepsLayout(box, fresh))
      {
        return false;
      }
      restyled.push_back({&box, css::ComputedStyle::Clone(fresh.Style())});
      if (const auto *text = DynamicDowncast<InlineTextBox>(box))
      {
        return text->Content() == Downcast<InlineTextBox>(fresh).Content();
      }
      const auto &element = Downcast<ElementBox>(box);
      const auto &freshElement = Downcast<ElementBox>(fresh);
      // FIXME: Restyle what's in an `<svg>` too.
      if (element.ReplacedContent() || freshElement.ReplacedContent()
          || (box.IsReplacedBox() && element.GetImage() != freshElement.GetImage()))
      {
        return false;
      }
      if (auto item = builder.UnmarkedListItems.find(&fresh); item != builder.UnmarkedListItems.end())
      {
        if (auto *marker = FindListMarker(tree, box, *node))
        {
          // Its number, and so its text, is the same.
          const auto *style =
            item->second->GetCachedPseudoStyle(css::PseudoElementIdentifier {css::PseudoElementType::Marker});
          if (!style || tree.GeneratedImage(*marker))
          {
            return false;
          }
          restyled.push_back({marker, css::ComputedStyle::Clone(*style)});
        }
      }
      const auto children = ChildrenBesidesMarkers(element, fresh, restyled);
      const auto *freshChild = freshElement.FirstChild();
      for (auto *child : children)
      {
        if (!freshChild || !ListRestyledBoxes(tree, *child, builder, *freshChild, restyled))
        {
          return false;
        }
        freshChild = freshChild->NextSibling();
      }
      return !freshChild;
    }
  }

  namespace
  {
    /// @brief Notes where @p fragment and what's in it are on their boxes, by @p fragmentsId, if they're of
    /// blocks that may be used again. @p isInTaken is whether it's in one that was taken from the last
    /// layout: what's in that is as it was then, even if an earlier pass laid it out some other way.
    void KeepFragmentsUnder(BoxFragment &fragment, uint64 fragmentsId, bool isInTaken) noexcept
    {
      const auto *box = DynamicDowncast<ElementBox>(*fragment.GeneratingBox);
      if (auto *cached = box ? box->ExistingCachedLayout() : nullptr)
      {
        if (isInTaken)
        {
          cached->ThisBlock = null;
        }
        isInTaken = isInTaken || cached->IsTaken;
        if (cached->ThisBlock)
        {
          cached->LastBlock = std::exchange(cached->ThisBlock, null);
        }
        if (cached->LastBlock)
        {
          auto isWhole = fragment.IsFirstForBox && fragment.IsLastForBox
                         && fragment.BorderBoxRect.Size() == cached->LastBlock->Size;
          cached->LastBlock->Fragment = isWhole ? &fragment : nullptr;
          cached->LastBlock->FragmentsId = fragmentsId;
        }
        cached->IsTaken = false;
      }
      for (auto &child : fragment.Children)
      {
        KeepFragmentsUnder(child, fragmentsId, isInTaken);
      }
    }

    /// @brief Deletes the last layout's fragments that are still on @p box and what's in it.
    void DropOwnedFragments(const ElementBox &box) noexcept
    {
      if (auto *cached = box.ExistingCachedLayout())
      {
        cached->OwnedFragment = nullptr;
      }
      for (const auto *child = box.FirstChild(); child; child = child->NextSibling())
      {
        if (const auto *element = DynamicDowncast<ElementBox>(*child))
        {
          DropOwnedFragments(*element);
        }
      }
    }
  }

  namespace
  {
    KRYS_NODISCARD uint64 NextFragmentsId() noexcept
    {
      static uint64 lastId = 0;
      return ++lastId;
    }
  }

  void BoxTree::TakeForNextPass(BoxFragment &root) const noexcept
  {
    const auto id = NextFragmentsId();
    KeepFragmentsUnder(root, id, false);
    DropOwnedFragments(*_root);
    _root->TakeFragments(id);
  }

  void BoxTree::KeepFragments(BoxFragment &root) noexcept
  {
    _fragmentsId = NextFragmentsId();
    _hadBothScrollbars = root.HasVerticalScrollbar && root.HasHorizontalScrollbar;
    _hadNoVerticalScrollbar = !root.HasVerticalScrollbar;
    _cachedSVGReferences = null;
    KeepFragmentsUnder(root, _fragmentsId, false);
    DropOwnedFragments(*_root);
  }

  void BoxTree::SetLastFragments(BoxFragment root) noexcept
  {
    _fragments = CreateUnique<BoxFragment>(krys::move(root));
  }

  void BoxTree::SizeImageRoot(const SVGSvgElement &root) noexcept
  {
    auto *box = DynamicDowncast<ElementBox>(const_cast<Box *>(BoxOf(root)));
    if (!box || root.ImageSize().IsEmpty())
    {
      return;
    }
    auto style = css::ComputedStyle::Clone(box->Style());
    SetImageRootSize(style, root.ImageSize());
    box->UpdateStyle(krys::move(style), nullptr);
    box->ForgetCachedLayouts();
  }

  void BoxTree::CacheSVGReferences(RefPtr<const SVGBoxEffects> effects) noexcept
  {
    _cachedSVGReferences = krys::move(effects);
  }

  Maybe<RefPtr<const SVGBoxEffects>> BoxTree::CachedSVGReferences() const noexcept
  {
    return _cachedSVGReferences;
  }

  void BoxTree::ForgetSVGReferences() const noexcept
  {
    _cachedSVGReferences = null;
  }

  void BoxTree::StartNextLayout() noexcept
  {
    _root->ForgetLayout();
    _root->TakeFragments(_fragmentsId);
  }

  namespace
  {
    /// @brief Puts @p replacement in place of @p box, which it returns.
    KRYS_NODISCARD UniquePtr<Box> SwapBox(const Box &box, UniquePtr<Box> replacement) noexcept
    {
      auto &parent = const_cast<ElementBox &>(box.Parent());
      auto *before = const_cast<Box *>(box.PreviousSibling());
      auto old = const_cast<Box &>(box).RemoveFromParent();
      parent.InsertChild(krys::move(replacement), before);
      return old;
    }

    /// @brief Whether @p box is in a list item, whose marker goes in the first block that holds a line.
    KRYS_NODISCARD bool IsInListItem(const Box &box) noexcept
    {
      for (const auto *around = &box.Parent(); !Is<InitialContainingBlock>(*around);
           around = &around->Parent())
      {
        if (around->Style().Display() == css::computed::Display::ListItem)
        {
          return true;
        }
      }
      return false;
    }

    /// @brief Whether where what's in @p box shows is up to more of its style than layout goes by.
    KRYS_NODISCARD bool MovesItsContent(const Box &box) noexcept
    {
      const auto &style = box.Style();
      return box.ClipsOverflow() || !style.Clip().IsAuto() || !style.Perspective().IsNone()
             || css::used::Preserves3D(style);
    }
  }

  const Box *BoxTree::ListMarkerOf(const Element &item) const noexcept
  {
    const auto *box = BoxOf(item);
    return box ? FindListMarker(*this, *box, item) : nullptr;
  }

  bool BoxTree::Restyle(Span<Element *const> elements, RestyledBoxes *restyledBoxes) noexcept
  {
    List<RestyledBox> restyled;
    for (auto *element : elements)
    {
      const auto *box = BoxOf(*element);
      const auto *style = element->ExistingComputedStyle();
      if (!box && !Is<SVGElement>(*element)
          && (!style || style->Display() != css::computed::Display::Contents))
      {
        // Nothing of it shows, or what it's in draws it.
        continue;
      }
      if (!box || Is<SVGElement>(*element) || element->IsInTopLayer())
      {
        return false;
      }
      HashMap<const Box *, utf8_string> markerTexts;
      HashMap<const Box *, MissingImageContent> missingImages;
      HashMap<const Box *, const StyleImage *> generatedImages;
      HashMap<const Box *, size_t> textOffsets;
      HashMap<const Box *, utf8_string> lastCharacters;
      auto builder =
        BoxTreeBuilder {*_document, markerTexts, missingImages, generatedImages, textOffsets, lastCharacters};
      builder.StandsInFor = this;
      const auto fresh = builder.CreateBox(*element, box->Parent().Style());
      if (!fresh || builder.UnreusableBoxes
          || !ListRestyledBoxes(*this, const_cast<Box &>(*box), builder, *fresh, restyled))
      {
        return false;
      }
    }
    for (auto &[box, style] : restyled)
    {
      const auto movedContent = restyledBoxes && MovesItsContent(*box);
      const auto wasTransformed = restyledBoxes && css::computed::AffectsTransform(box->Style());
      box->UpdateStyle(krys::move(style), nullptr);
      if (!restyledBoxes)
      {
        continue;
      }
      restyledBoxes->MayMoveContent = restyledBoxes->MayMoveContent || movedContent || MovesItsContent(*box);
      restyledBoxes->AreTransformed =
        restyledBoxes->AreTransformed || wasTransformed || css::computed::AffectsTransform(box->Style());
      for (const Box *around = box; restyledBoxes->Boxes.insert(around).second; around = &around->Parent())
      {
        if (Is<InitialContainingBlock>(*around))
        {
          break;
        }
      }
    }
    return true;
  }

  UniquePtr<Box> BoxTree::MovedBoxes::Take(Box &box) noexcept
  {
    _boxes.push_back(
      {&box, &const_cast<ElementBox &>(box.Parent()), const_cast<Box *>(box.PreviousSibling())});
    return box.RemoveFromParent();
  }

  void BoxTree::MovedBoxes::PutBack() noexcept
  {
    // Those taken after one had it before them no more.
    for (const auto &[moved, parent, previous] : _boxes | std::views::reverse)
    {
      auto box = moved->RemoveFromParent();
      box->SetIsTaken(false);
      parent->InsertChild(krys::move(box), previous);
    }
    _boxes.clear();
  }

  Maybe<BoxTree::Replacement> BoxTree::CreateReplacement(Element &element) const noexcept
  {
    const auto *box = BoxOf(element);
    // `::first-letter` and `::first-line` reach into what they're not on.
    if (!box || !box->IsReusable() || _hasFirstLetters || _hasFirstLines || _hasVerticalText
        || element.IsInTopLayer() || IsInListItem(*box))
    {
      return null;
    }
    auto replacement = Replacement {};
    HashMap<const Box *, utf8_string> markerTexts;
    HashMap<const Box *, const StyleImage *> generatedImages;
    HashMap<const Box *, size_t> textOffsets;
    auto builder = BoxTreeBuilder {*_document,      markerTexts, replacement.MissingImages,
                                   generatedImages, textOffsets, replacement.LastCharacters};
    builder.Previous.emplace(PreviousBoxes {_boxes, _lastCharacters, _fragmentsId, &replacement.Moved});
    if (const auto *style = element.ExistingComputedStyle())
    {
      builder.NotePseudoElements(*style);
      builder.InstantiateCounters(element, *style);
    }
    replacement.NewBox = builder.CreateBox(element, box->Parent().Style());
    builder.EndCounterScope(element);
    if (replacement.NewBox)
    {
      builder.AllowReuse(*replacement.NewBox, element, 0, 0);
    }
    const auto lastCharacterIn = [](const HashMap<const Box *, utf8_string> &characters, const Box *of)
    {
      auto it = characters.find(of);
      return it == characters.end() ? utf8_string(u8" ") : it->second;
    };
    if (!replacement.NewBox || !replacement.NewBox->IsReusable() || builder.UnreusableBoxes
        || builder.HasFirstLetters || builder.HasFirstLines || builder.HasVerticalText || builder.HasSubgrids
        || !builder.TopLayerBoxes.empty() || !markerTexts.empty() || !generatedImages.empty()
        || !textOffsets.empty()
        || lastCharacterIn(replacement.LastCharacters, replacement.NewBox.get())
             != lastCharacterIn(_lastCharacters, box))
    {
      return null;
    }
    return replacement;
  }

  namespace
  {
    /// @brief Lists the boxes in @p parent, which SVG elements generated, with those elements.
    /// @return Whether they did generate all of them.
    KRYS_NODISCARD bool ListSVGContentBoxes(const ElementBox &parent,
                                            List<Pair<const ElementBox *, const Element *>> &boxes) noexcept
    {
      for (const auto *child = parent.FirstChild(); child; child = child->NextSibling())
      {
        const auto *box = DynamicDowncast<ElementBox>(*child);
        const auto *element = box ? DynamicDowncast<SVGElement>(box->GeneratingNode()) : nullptr;
        if (!element || Is<InitialContainingBlock>(*box) || !element->ExistingComputedStyle())
        {
          return false;
        }
        boxes.push_back({box, element});
        if (!ListSVGContentBoxes(*box, boxes))
        {
          return false;
        }
      }
      return true;
    }
  }

  bool BoxTree::RestyleSVGContent(SVGSvgElement &svg) noexcept
  {
    const auto *box = DynamicDowncast<ElementBox>(BoxOf(svg));
    const auto *style = svg.ExistingComputedStyle();
    List<Pair<const ElementBox *, const Element *>> boxes;
    if (!box || !box->ReplacedContent() || !style || !ListSVGContentBoxes(*box->ReplacedContent(), boxes))
    {
      return false;
    }
    const_cast<ElementBox &>(*box->ReplacedContent()).UpdateStyle(SVGContentStyle(*style), nullptr);
    for (const auto &[content, element] : boxes)
    {
      const_cast<ElementBox &>(*content).UpdateStyle(
        css::ComputedStyle::Clone(*element->ExistingComputedStyle()), nullptr);
    }
    return true;
  }

  UniquePtr<ElementBox> BoxTree::ReplaceSVGContent(SVGSvgElement &svg) noexcept
  {
    const auto *box = DynamicDowncast<ElementBox>(BoxOf(svg));
    const auto *style = svg.ExistingComputedStyle();
    if (!box || !box->ReplacedContent() || !style || _hasFirstLetters || _hasFirstLines || _hasVerticalText)
    {
      return nullptr;
    }
    HashMap<const Box *, utf8_string> markerTexts;
    HashMap<const Box *, MissingImageContent> missingImages;
    HashMap<const Box *, const StyleImage *> generatedImages;
    HashMap<const Box *, size_t> textOffsets;
    HashMap<const Box *, utf8_string> lastCharacters;
    auto builder =
      BoxTreeBuilder {*_document, markerTexts, missingImages, generatedImages, textOffsets, lastCharacters};
    auto content = builder.CreateSVGContent(svg, *style);
    if (!builder.ForeignRoots.empty() || builder.HasFirstLetters || builder.HasFirstLines
        || builder.HasVerticalText || !markerTexts.empty() || !missingImages.empty()
        || !generatedImages.empty() || !textOffsets.empty())
    {
      return nullptr;
    }
    auto previousCharacter = utf8_string(u8" ");
    for (auto *root : builder.SVGTextRoots)
    {
      AssignBoxTreeFirstLineStyles(*this, *root, nullptr, previousCharacter);
      AdjustSVGTextBoxes(const_cast<ElementBox &>(Downcast<ElementBox>(*root->FirstChild())));
    }
    UnlistBoxes(*box->ReplacedContent());
    auto &added = *content;
    auto old = const_cast<ElementBox &>(*box).SetReplacedContent(krys::move(content));
    ListBoxes(added);
    return old;
  }

  UniquePtr<Box> BoxTree::Replace(const Box &box, Replacement &replacement) noexcept
  {
    // Layout asks for what the images without a file show.
    for (auto &[missing, content] : replacement.MissingImages)
    {
      _missingImages.insert_or_assign(missing, krys::move(content));
    }
    return SwapBox(box, krys::move(replacement.NewBox));
  }

  void BoxTree::UndoReplace(const Box &box, UniquePtr<Box> old, Replacement &replacement) noexcept
  {
    replacement.Moved.PutBack();
    const auto undone = SwapBox(box, krys::move(old));
    UnlistBoxes(*undone);
  }

  void BoxTree::ForgetOtherBlocks(const ElementBox &box) const noexcept
  {
    box.ForgetOtherBlocks(_fragmentsId);
  }

  void BoxTree::ListReplacement(const Box &old, Box &box, BoxFragment &fragment,
                                Replacement &replacement) noexcept
  {
    replacement.Moved.Keep();
    UnlistBoxes(old);
    for (auto &[ended, character] : replacement.LastCharacters)
    {
      _lastCharacters.insert_or_assign(ended, krys::move(character));
    }
    ListBoxes(box);
    KeepFragmentsUnder(fragment, _fragmentsId, false);
  }

  void BoxTree::KeepUpdatedFragment(BoxFragment &fragment) const noexcept
  {
    KeepFragmentsUnder(fragment, _fragmentsId, false);
  }

  const CachedBlock *BoxTree::LastBlockOf(const ElementBox &box) const noexcept
  {
    const auto *cached = box.ExistingCachedLayout();
    if (!cached)
    {
      return nullptr;
    }
    const CachedBlock *lastBlock = cached->LastBlock ? &*cached->LastBlock : nullptr;
    for (const auto *block : {lastBlock, static_cast<const CachedBlock *>(cached->UpdatedBlock.get())})
    {
      if (block && block->Fragment && block->FragmentsId == _fragmentsId)
      {
        return block;
      }
    }
    return nullptr;
  }

  namespace
  {
    struct NodeCounts
    {
      size_t Elements {0};
      size_t Texts {0};
    };

    /// @brief Counts @p element and what's in it, but for shadow trees.
    void CountNodesUnder(const Element &element, NodeCounts &counts) noexcept
    {
      ++counts.Elements;
      for (const auto *child = element.FirstChild(); child; child = child->NextSibling())
      {
        if (const auto *childElement = DynamicDowncast<Element>(*child))
        {
          CountNodesUnder(*childElement, counts);
        }
        else
        {
          counts.Texts += Is<web::Text>(*child);
        }
      }
    }
  }

  BoxTree BoxTree::Build(Document &document, UniquePtr<BoxTree> previous) noexcept
  {
    auto tree = BoxTree(document, CreateUnique<InitialContainingBlock>(css::ComputedStyle::Create()));
    auto untransformedTexts = HashMap<const Box *, utf8_string> {};
    auto previousCharacter = utf8_string(u8" ");
    if (auto documentElement = document.DocumentElement())
    {
      if (previous)
      {
        // The boxes that aren't taken are there until the end, so that no new one has their addresses.
        tree._missingImages = krys::move(previous->_missingImages);
        tree._lastCharacters = krys::move(previous->_lastCharacters);
      }
      auto builder =
        BoxTreeBuilder {document,          tree._markerTexts,   tree._missingImages, tree._generatedImages,
                        tree._textOffsets, tree._lastCharacters};
      auto counts = NodeCounts {};
      CountNodesUnder(*documentElement, counts);
      builder.CounterSets.reserve(counts.Elements);
      if (!previous)
      {
        tree._boxes.reserve(counts.Elements + counts.Texts);
      }
      if (previous)
      {
        builder.Previous.emplace(
          PreviousBoxes {previous->_boxes, tree._lastCharacters, previous->_fragmentsId});
        builder.HasFirstLetters = previous->_hasFirstLetters;
        builder.HasFirstLines = previous->_hasFirstLines;
        builder.HasVerticalText = previous->_hasVerticalText;
      }
      if (const auto *style = documentElement->ExistingComputedStyle();
          style && style->Display() != css::computed::Display::None)
      {
        builder.NotePseudoElements(*style);
        builder.InstantiateCounters(*documentElement, *style);
      }
      if (auto box = builder.CreateBox(*documentElement, tree._root->Style()); box && box->IsBlockLevelBox())
      {
        tree._root->AppendChild(krys::move(box));
      }
      // Over the page in the order they were added, each over its backdrop.
      for (const auto &element : document.TopLayerElements())
      {
        auto box = builder.TopLayerBoxes.find(element.get());
        if (box == builder.TopLayerBoxes.end())
        {
          continue;
        }
        const auto identifier = css::PseudoElementIdentifier {css::PseudoElementType::Backdrop};
        // The one that's been resolved has its animations.
        const auto *elementStyle = element->ExistingComputedStyle();
        const auto *resolved = elementStyle ? elementStyle->GetCachedPseudoStyle(identifier) : nullptr;
        auto backdropStyle = resolved ? css::ComputedStyle::ClonePtr(*resolved) : nullptr;
        if (!backdropStyle)
        {
          if (auto fresh = element->StyleResolver().StyleForPseudoElement(
                *element, css::PseudoElementRequest(identifier), {elementStyle}))
          {
            backdropStyle = krys::move(fresh->Style);
          }
        }
        if (backdropStyle && backdropStyle->Display() != css::computed::Display::None)
        {
          css::LoadPendingResources(*backdropStyle, document);
          auto backdrop = CreateUnique<ElementBox>(
            Box::ElementAttributes {Box::NodeType::GenericElement, Box::AnonymousBox::Yes},
            krys::move(*backdropStyle));
          tree._backdropElements.insert_or_assign(backdrop.get(), element);
          tree._root->AppendChild(krys::move(backdrop));
        }
        tree._root->AppendChild(krys::move(box->second));
      }
      if (builder.HasSubgrids)
      {
        BoxTreeBuilder::ResetSubgridSizesUnder(*tree._root);
        for (auto *root : builder.ForeignRoots)
        {
          BoxTreeBuilder::ResetSubgridSizesUnder(*root);
        }
      }
      tree._hasFirstLetters = builder.HasFirstLetters;
      tree._hasFirstLines = builder.HasFirstLines;
      tree._hasVerticalText = builder.HasVerticalText;
      if (tree._hasFirstLetters)
      {
        builder.SplitFirstLetters(*tree._root);
      }
      for (auto *root : builder.ForeignRoots)
      {
        builder.SplitFirstLetters(*root);
        AssignBoxTreeFirstLineStyles(tree, *root, &builder.UntransformedTexts, previousCharacter);
      }
      for (auto *root : builder.SVGTextRoots)
      {
        builder.SplitFirstLetters(*root);
        AssignBoxTreeFirstLineStyles(tree, *root, nullptr, previousCharacter);
        AdjustSVGTextBoxes(const_cast<ElementBox &>(Downcast<ElementBox>(*root->FirstChild())));
      }
      untransformedTexts = krys::move(builder.UntransformedTexts);
    }
    if (tree._hasFirstLines)
    {
      AssignBoxTreeFirstLineStyles(tree, *tree._root, &untransformedTexts, previousCharacter);
    }
    if (previous)
    {
      tree._hadBothScrollbars = previous->_hadBothScrollbars;
      tree._hadNoVerticalScrollbar = previous->_hadNoVerticalScrollbar;
      tree._tableSizes = previous->_tableSizes;
      tree._boxes = krys::move(previous->_boxes);
      tree.UnlistBoxes(*previous->_root);
    }
    tree.ListBoxes(*tree._root);
    for (auto &[node, boxes] : tree._textBoxes)
    {
      std::ranges::sort(boxes, {}, [&](const Box *box) { return tree.TextOffset(*box); });
    }
    return tree;
  }

  void BoxTree::ListBoxes(Box &box) noexcept
  {
    if (box.IsTaken())
    {
      box.SetIsTaken(false);
      return;
    }
    const auto *node = box.GeneratingNode();
    if (node && Is<web::Text>(*node))
    {
      // A first letter's own box is its text's, with a text box in it.
      const auto *textBox = box.IsInlineTextBox() ? &box : Downcast<ElementBox>(box).FirstChild();
      if (textBox && textBox->IsInlineTextBox() && (textBox != &box || _textOffsets.contains(&box)))
      {
        _textBoxes[node].push_back(textBox);
      }
    }
    // The outermost of an element's comes first.
    if (node && !box.IsListMarkerBox() && box.IsInlineTextBox() == Is<web::Text>(*node))
    {
      _boxes.try_emplace(node, &box);
    }
    const auto *element = DynamicDowncast<ElementBox>(box);
    if (!element)
    {
      return;
    }
    if (const auto *content = element->ReplacedContent())
    {
      ListBoxes(const_cast<ElementBox &>(*content));
    }
    for (const auto *child = element->FirstChild(); child; child = child->NextSibling())
    {
      ListBoxes(const_cast<Box &>(*child));
    }
  }

  void BoxTree::UnlistBoxes(const Box &box) noexcept
  {
    if (const auto *node = box.GeneratingNode())
    {
      if (auto it = _boxes.find(node); it != _boxes.end() && it->second == &box)
      {
        _boxes.erase(it);
      }
    }
    _missingImages.erase(&box);
    _lastCharacters.erase(&box);
    const auto *element = DynamicDowncast<ElementBox>(box);
    if (!element)
    {
      return;
    }
    if (const auto *content = element->ReplacedContent())
    {
      UnlistBoxes(*content);
    }
    for (const auto *child = element->FirstChild(); child; child = child->NextSibling())
    {
      UnlistBoxes(*child);
    }
  }

  size_t BoxTree::TextOffset(const Box &box) const noexcept
  {
    auto it = _textOffsets.find(&box);
    return it != _textOffsets.end() ? it->second : 0;
  }

  Document &BoxTree::GetDocument() const noexcept
  {
    return *_document;
  }

  Span<const Box *const> BoxTree::TextBoxesOf(const web::Text &text) const noexcept
  {
    if (auto several = _textBoxes.find(&text); several != _textBoxes.end())
    {
      return Span<const Box *const>(several->second);
    }
    auto it = _boxes.find(&text);
    return it != _boxes.end() ? Span<const Box *const>(&it->second, 1) : Span<const Box *const> {};
  }

  const Box *BoxTree::BoxOf(const Node &node) const noexcept
  {
    auto it = _boxes.find(&node);
    return it != _boxes.end() ? it->second : nullptr;
  }

  Node *BoxTree::GeneratingNode(const Box &box) const noexcept
  {
    return box.GeneratingNode();
  }

  Element *BoxTree::GeneratingElement(const Box &box) const noexcept
  {
    return DynamicDowncast<Element>(GeneratingNode(box));
  }

  Element *BoxTree::BackdropElement(const Box &box) const noexcept
  {
    auto it = _backdropElements.find(&box);
    return it != _backdropElements.end() ? it->second.get() : nullptr;
  }

  utf8_stringview BoxTree::MarkerText(const Box &box) const noexcept
  {
    auto it = _markerTexts.find(&box);
    return it != _markerTexts.end() ? utf8_stringview(it->second) : utf8_stringview {};
  }

  const StyleImage *BoxTree::GeneratedImage(const Box &box) const noexcept
  {
    auto it = _generatedImages.find(&box);
    return it != _generatedImages.end() ? it->second : nullptr;
  }

  const MissingImageContent *BoxTree::MissingImage(const Box &box) const noexcept
  {
    auto it = _missingImages.find(&box);
    return it != _missingImages.end() ? &it->second : nullptr;
  }
}
