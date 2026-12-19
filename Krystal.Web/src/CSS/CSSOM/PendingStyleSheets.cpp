#include "Krystal.Web/CSS/CSSOM/PendingStyleSheets.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/TypeCast.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include "Krystal.Web/DOM/Nodes/ProcessingInstruction.hpp"
#include "Krystal.Web/HTML/Elements/HTMLHeadElement.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    template <typename T, typename U>
    KRYS_NODISCARD bool HoldsOwner(const List<WeakPtr<T>> &owners, const U &owner) noexcept
    {
      return std::ranges::any_of(owners, [&](const WeakPtr<T> &item) { return item.get() == &owner; });
    }

    template <typename T, typename U>
    bool RemoveOwner(List<WeakPtr<T>> &owners, const U &owner) noexcept
    {
      return std::erase_if(owners, [&](const WeakPtr<T> &item) { return item.get() == &owner; });
    }

    /// @brief Whether any of @p owners is still there; a destroyed owner's sheet no longer loads.
    template <typename T>
    KRYS_NODISCARD bool HoldsLiveOwner(const List<WeakPtr<T>> &owners) noexcept
    {
      return std::ranges::any_of(owners, [](const WeakPtr<T> &item) { return item.get() != nullptr; });
    }
  }

  PendingStyleSheets::PendingStyleSheets() noexcept = default;

  PendingStyleSheets::~PendingStyleSheets() noexcept = default;

  void PendingStyleSheets::Add(const Element &owner) noexcept
  {
    krys_debug_assert(!Contains(owner));
    bool isInHead = false;
    for (auto *ancestor = owner.ParentElement(); ancestor && !isInHead; ancestor = ancestor->ParentElement())
    {
      isInHead = Is<HTMLHeadElement>(*ancestor);
    }
    (isInHead ? _inHead : _inBody).push_back(CreateWeakPtr(&owner));
  }

  void PendingStyleSheets::Add(const ProcessingInstruction &owner) noexcept
  {
    krys_debug_assert(!Contains(owner));
    _processingInstructions.push_back(CreateWeakPtr(&owner));
  }

  bool PendingStyleSheets::Remove(const Element &owner) noexcept
  {
    return RemoveOwner(_inHead, owner) || RemoveOwner(_inBody, owner);
  }

  bool PendingStyleSheets::Remove(const ProcessingInstruction &owner) noexcept
  {
    return RemoveOwner(_processingInstructions, owner);
  }

  bool PendingStyleSheets::Any() const noexcept
  {
    return AnyBeforeBody() || AnyInBody();
  }

  bool PendingStyleSheets::AnyBeforeBody() const noexcept
  {
    return HoldsLiveOwner(_inHead) || HoldsLiveOwner(_processingInstructions);
  }

  bool PendingStyleSheets::AnyInBody() const noexcept
  {
    return HoldsLiveOwner(_inBody);
  }

  bool PendingStyleSheets::Contains(const Element &owner) const noexcept
  {
    return HoldsOwner(_inHead, owner) || ContainsInBody(owner);
  }

  bool PendingStyleSheets::ContainsInBody(const Element &owner) const noexcept
  {
    return HoldsOwner(_inBody, owner);
  }

  bool PendingStyleSheets::Contains(const ProcessingInstruction &owner) const noexcept
  {
    return HoldsOwner(_processingInstructions, owner);
  }
}
