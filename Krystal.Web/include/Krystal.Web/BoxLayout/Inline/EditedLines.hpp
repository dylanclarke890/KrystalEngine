#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/BoxLayout/Fragments/BoxFragment.hpp"
#include "Krystal.Web/BoxLayout/Inline/InlineFormattingContext.hpp"

namespace krys::web::layout
{
  /// @brief The lines of a block of text that has changed: those before the change stay, all but the last, as
  /// a word that's shorter now may fit on it; and those after it do from where one starts at the same place
  /// in the text as it did.
  class EditedLines
  {
  public:
    /// @brief Lays out lines, and says whether it stopped where the rest are known.
    using LayOutLines = Func<Maybe<InlineLayoutResult>(const InlineLinesToLayOut &, bool &)>;

  private:
    /// @brief A place in the text: how many boxes are before it, and an offset in the next.
    struct Position
    {
      size_t Box {0};
      size_t Offset {0};

      KRYS_NODISCARD auto operator<=>(const Position &) const noexcept = default;
    };

    List<const Box *> _oldBoxes;
    List<const Box *> _boxes;
    const BoxFragment *_oldFragment {nullptr};
    float _contentTop {0.f};

    /// @brief Where the first change is, in both, and where what's the same after the last starts in each.
    Position _start;
    Position _oldEnd;
    Position _end;

    /// @brief Where each old line starts, or null if that's not known.
    List<Maybe<Position>> _oldStarts;

    size_t _linesBefore {0};

    /// @brief The old line that the first one kept after the change was, if any is, and how far down it goes.
    Maybe<size_t> _firstAfter;
    LayoutUnit _moved;

    EditedLines() noexcept = default;

  public:
    /// @brief What can stay of the lines of @p oldBox, laid out as @p oldFragment, now that it's @p box,
    /// whose content is @p width wide and starts at @p contentTopLeft; null if anything but its text may
    /// decide them.
    KRYS_NODISCARD static Maybe<EditedLines> Find(const ElementBox &oldBox, const BoxFragment &oldFragment,
                                                  const ElementBox &box, LayoutUnit width,
                                                  LayoutPoint contentTopLeft) noexcept;

    /// @brief Lays out the lines that don't stay by @p layOut, or gives null if they can't be by themselves.
    KRYS_NODISCARD Maybe<InlineLayoutResult> LayOut(const LayOutLines &layOut) noexcept;

    KRYS_NODISCARD size_t LinesBefore() const noexcept
    {
      return _linesBefore;
    }

    void AddLinesBefore(BoxFragment &fragment) const noexcept;

    /// @brief Adds the lines that stay after the others, once @p fragment has those.
    void AddLinesAfter(BoxFragment &fragment) const noexcept;

  private:
    /// @brief Works out what's changed.
    void Compare() noexcept;

    /// @brief @p position, after the last change, in the old text.
    KRYS_NODISCARD Position InOldText(Position position) const noexcept;

    /// @brief @p position, after the last change in the old text, in the new.
    KRYS_NODISCARD Position InText(Position position) const noexcept;
  };
}
