#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"

namespace krys::web
{
  class Element;
  class ProcessingInstruction;
}

namespace krys::web::css
{
  /// @brief The top-level style sheets of a tree that are still loading (not their `@import`s), by where
  /// their owners are: until those in the head are loaded, nothing is rendered, and until those in the body
  /// are, what follows them isn't.
  class PendingStyleSheets
  {
    KRYS_NON_COPY_MOVABLE(PendingStyleSheets);

  private:
    List<WeakPtr<const Element>> _inHead;
    List<WeakPtr<const Element>> _inBody;
    List<WeakPtr<const ProcessingInstruction>> _processingInstructions;

  public:
    PendingStyleSheets() noexcept;

    ~PendingStyleSheets() noexcept;

    void Add(const Element &owner) noexcept;

    void Add(const ProcessingInstruction &owner) noexcept;

    /// @return Whether @p owner's sheet was pending.
    bool Remove(const Element &owner) noexcept;

    /// @return Whether @p owner's sheet was pending.
    bool Remove(const ProcessingInstruction &owner) noexcept;

    KRYS_NODISCARD bool Any() const noexcept;

    /// @brief Whether a sheet that holds up all rendering is pending: one in the head, or a processing
    /// instruction's.
    KRYS_NODISCARD bool AnyBeforeBody() const noexcept;

    KRYS_NODISCARD bool AnyInBody() const noexcept;

    KRYS_NODISCARD bool Contains(const Element &owner) const noexcept;

    KRYS_NODISCARD bool ContainsInBody(const Element &owner) const noexcept;

    KRYS_NODISCARD bool Contains(const ProcessingInstruction &owner) const noexcept;
  };
}
