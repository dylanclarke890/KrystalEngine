#include "Krystal.Web/CSS/Resolution/Rules/MatchedDeclarationsCache.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Web/CSS/Cascade/ComputedStyle/ComputedStyle+GettersInlines.hpp"
#include "Krystal.Web/CSS/Fonts/CSSFontSelector.hpp"
#include "Krystal.Web/CSS/Properties/Computed/InitialValues.hpp"
#include "Krystal.Web/CSS/Values/Computed/Numbers/LengthResolution.hpp"
#include "Krystal.Web/CSS/Variables/Computed/CustomProperty.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/DOM/Nodes/Element.hpp"
#include <algorithm>

namespace krys::web::css
{
  namespace
  {
    /// @brief The most styles kept for one hash.
    constexpr size_t MaximumEntriesPerHash = 4;

    /// @brief How many additions there are between sweeps.
    constexpr uint32 AdditionsBetweenSweeps = 100;
  }

  MatchedDeclarationsCache::MatchedDeclarationsCache() noexcept = default;

  MatchedDeclarationsCache::~MatchedDeclarationsCache() noexcept = default;

  bool MatchedDeclarationsCache::IsCacheable(const Element &element, const ComputedStyle &style,
                                             const ComputedStyle &parentStyle) noexcept
  {
    auto &document = element.NodeDocument();
    // The root element's style is its own, and the document reads what its declarations set (such as an
    // explicit writing mode) while they're applied.
    if (&element == document.DocumentElement().get())
    {
      return false;
    }
    // A pseudo-element with an argument (`::highlight(name)`) has a style per argument.
    if (style.PseudoElementNameArgument() != null)
    {
      return false;
    }
    // These depend on more than the declarations and the parent's style: the element's attributes (`attr()`
    // in `content`), its position in the tree, its containers and anchors, or values picked per element.
    if (style.HasAttrContent() || (style.GetPseudoElementType() && parentStyle.HasAttrContent())
        || style.UsesContainerUnits() || style.UsesTreeCountingFunctions() || style.UsesAnchorFunctions()
        || element.HasRandomCachingKeyMap())
    {
      return false;
    }
    // Zoom and writing modes change how the declarations apply.
    if (style.Zoom() != computed::InitialZoom()
        || style.GetWritingMode().ComputedWritingMode() != computed::InitialWritingMode()
        || style.GetWritingMode().ComputedTextDirection() != computed::InitialDirection())
    {
      return false;
    }
    // A style built before a font change is resolved may use fonts that are no longer current.
    auto &fontSelector = document.GetFontSelector();
    return style.GetFontCascade().IsCurrent(fontSelector)
           && parentStyle.GetFontCascade().IsCurrent(fontSelector);
  }

  bool
    MatchedDeclarationsCache::Entry::IsUsableAfterFirstProperties(const ComputedStyle &style) const noexcept
  {
    // The properties applied first decide how lengths and colours resolve.
    return style.UsedZoom() == Style->UsedZoom() && style.ColorScheme() == Style->ColorScheme()
           && EqualForLengthResolution(style, *Style);
  }

  uint32 MatchedDeclarationsCache::ComputeHash(
    const MatchResult &matchResult, const computed::CustomPropertyMap &inheritedCustomProperties) noexcept
  {
    if (matchResult.IsCompletelyNonCacheable)
    {
      return 0;
    }
    // A style from only partly cacheable author declarations isn't worth keeping.
    bool onlyAuthor = matchResult.UserAgentDeclarations.empty() && matchResult.UserDeclarations.empty();
    if (onlyAuthor
        && std::ranges::none_of(matchResult.AuthorDeclarations, [](const MatchedProperties &properties)
                                { return properties.IsCacheable == IsCacheable::Yes; }))
    {
      return 0;
    }
    auto hash = static_cast<uint32>(
      CombineFastHashes(FastHash<MatchResult> {}(matchResult), &inheritedCustomProperties));
    // 0 is for no hash.
    return hash ? hash : 1;
  }

  auto MatchedDeclarationsCache::Find(uint32 hash, const MatchResult &matchResult,
                                      const computed::CustomPropertyMap &inheritedCustomProperties,
                                      const ComputedStyle &parentStyle) noexcept -> Maybe<Result>
  {
    auto it = hash ? _entries.find(hash) : _entries.end();
    if (it == _entries.end())
    {
      return {};
    }

    // An entry whose parent's inherited properties are equal too is a whole match; otherwise the first with
    // the same declarations and inherited custom properties will do for the non-inherited properties.
    const Entry *sameDeclarations = nullptr;
    for (auto &entry : it->second)
    {
      if (!matchResult.CacheablePropertiesEqual(*entry.MatchResult)
          || &entry.ParentStyle->InheritedCustomProperties() != &inheritedCustomProperties)
      {
        continue;
      }
      if (parentStyle.InheritedEqual(*entry.ParentStyle)
          && parentStyle.InheritedEqualFastPath(*entry.ParentStyle))
      {
        return Result {.Entry = entry, .InheritedEqual = true};
      }
      sameDeclarations = &entry;
    }
    if (sameDeclarations)
    {
      return Result {.Entry = *sameDeclarations, .InheritedEqual = false};
    }
    return {};
  }

  void MatchedDeclarationsCache::Add(const ComputedStyle &style, const ComputedStyle &parentStyle,
                                     uint32 hash, const MatchResult &matchResult) noexcept
  {
    krys_debug_assert(hash);
    if (++_additionsSinceSweep >= AdditionsBetweenSweeps)
    {
      Sweep();
    }

    // The styles are copies: the ones given may still change. Only their parts are ever shared.
    auto &entries = _entries[hash];
    if (entries.size() < MaximumEntriesPerHash)
    {
      entries.push_back(
        {ShareRefPtr(&matchResult), ComputedStyle::ClonePtr(style), ComputedStyle::ClonePtr(parentStyle)});
    }
  }

  void MatchedDeclarationsCache::Remove(uint32 hash) noexcept
  {
    _entries.erase(hash);
  }

  void MatchedDeclarationsCache::Invalidate() noexcept
  {
    _entries.clear();
  }

  void MatchedDeclarationsCache::RemoveEntriesWhere(const Func<bool(const Entry &)> &predicate) noexcept
  {
    for (auto &[hash, entries] : _entries)
    {
      std::erase_if(entries, predicate);
    }
    std::erase_if(_entries, [](const auto &hashAndEntries) { return hashAndEntries.second.empty(); });
  }

  void MatchedDeclarationsCache::ClearEntriesAffectedByViewportUnits() noexcept
  {
    RemoveEntriesWhere([](const Entry &entry) { return entry.Style->UsesViewportUnits(); });
  }

  void MatchedDeclarationsCache::Sweep() noexcept
  {
    _additionsSinceSweep = 0;
    // An element given a new inline style or presentational hints leaves its old declarations held only
    // here, and no element can match them again.
    auto onlyHeldHere = [](const List<MatchedProperties> &declarations)
    {
      return std::ranges::any_of(declarations, [](const MatchedProperties &properties)
                                 { return properties.Properties->HasOneRef(); });
    };
    RemoveEntriesWhere(
      [&](const Entry &entry)
      {
        auto &result = *entry.MatchResult;
        return onlyHeldHere(result.UserAgentDeclarations) || onlyHeldHere(result.UserDeclarations)
               || onlyHeldHere(result.AuthorDeclarations);
      });
  }
}
