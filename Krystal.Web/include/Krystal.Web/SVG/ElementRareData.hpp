#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Containers/WeakSet.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/UniquePtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Web/SVG/ResourceElementClient.hpp"

namespace krys::web
{
  class SVGElement;
}

namespace krys::web::css
{
  class ComputedStyle;
  class MutableStyleProperties;
}

namespace krys::web::svg
{
  class ConditionalProcessingAttributes;

  /// @brief What an SVG element keeps that few elements need. The element creates it on first use.
  class ElementRareData final
  {
    KRYS_NON_COPY_MOVABLE(ElementRareData);

  private:
    // The elements whose URL references (`href`) resolve to this element, and the element this one's resolves
    // to. Each side holds the other weakly, so neither keeps the other alive.
    WeakSet<SVGElement> _referencingElements;
    WeakPtr<SVGElement> _referenceTarget;

    // The renderers whose properties refer to this element by URL (`fill: url(#paint)`, `clip-path`).
    WeakSet<ResourceElementClient> _referencingCSSClients;

    // The copies of this element in `<use>` shadow trees, and, for a copy, the element it copies.
    WeakSet<SVGElement> _instances;
    WeakPtr<SVGElement> _correspondingElement;
    bool _instanceUpdatesBlocked {false};

    // The presentation attributes SMIL animations set, and the style the element would have without them (the
    // base value the animations start from), which is computed while an animation asks for it.
    RefPtr<css::MutableStyleProperties> _animatedSMILStyleProperties;
    UniquePtr<css::ComputedStyle> _overrideComputedStyle;
    bool _useOverrideComputedStyle {false};
    bool _overrideComputedStyleIsStale {false};

    UniquePtr<ConditionalProcessingAttributes> _conditionalProcessingAttributes;

  public:
    ElementRareData() noexcept;

    ~ElementRareData() noexcept;

#pragma region URL references

    KRYS_NODISCARD WeakSet<SVGElement> &ReferencingElements() noexcept
    {
      return _referencingElements;
    }

    KRYS_NODISCARD const WeakSet<SVGElement> &ReferencingElements() const noexcept
    {
      return _referencingElements;
    }

    KRYS_NODISCARD SVGElement *ReferenceTarget() const noexcept
    {
      return _referenceTarget.get();
    }

    void SetReferenceTarget(SVGElement *target) noexcept
    {
      _referenceTarget = CreateWeakPtr(target);
    }

    KRYS_NODISCARD WeakSet<ResourceElementClient> &ReferencingCSSClients() noexcept
    {
      return _referencingCSSClients;
    }

    KRYS_NODISCARD const WeakSet<ResourceElementClient> &ReferencingCSSClients() const noexcept
    {
      return _referencingCSSClients;
    }

#pragma endregion

#pragma region Use element instances

    KRYS_NODISCARD WeakSet<SVGElement> &Instances() noexcept
    {
      return _instances;
    }

    KRYS_NODISCARD const WeakSet<SVGElement> &Instances() const noexcept
    {
      return _instances;
    }

    KRYS_NODISCARD SVGElement *CorrespondingElement() const noexcept
    {
      return _correspondingElement.get();
    }

    void SetCorrespondingElement(SVGElement *element) noexcept
    {
      _correspondingElement = CreateWeakPtr(element);
    }

    KRYS_NODISCARD bool InstanceUpdatesBlocked() const noexcept
    {
      return _instanceUpdatesBlocked;
    }

    void SetInstanceUpdatesBlocked(bool blocked) noexcept
    {
      _instanceUpdatesBlocked = blocked;
    }

#pragma endregion

#pragma region SMIL animation

    KRYS_NODISCARD css::MutableStyleProperties *AnimatedSMILStyleProperties() const noexcept
    {
      return _animatedSMILStyleProperties.get();
    }

    KRYS_NODISCARD css::MutableStyleProperties &EnsureAnimatedSMILStyleProperties() noexcept;

    KRYS_NODISCARD bool UseOverrideComputedStyle() const noexcept
    {
      return _useOverrideComputedStyle;
    }

    void SetUseOverrideComputedStyle(bool use) noexcept
    {
      _useOverrideComputedStyle = use;
    }

    /// @brief Marks the style without SMIL animations as needing computing again, as the element's style
    /// changed for another reason.
    void InvalidateOverrideComputedStyle() noexcept
    {
      _overrideComputedStyleIsStale = true;
    }

    /// @brief The computed style of @p element without CSS or SMIL animations or transitions, if an animation
    /// asked for it (`SetUseOverrideComputedStyle`), else null.
    KRYS_NODISCARD const css::ComputedStyle *
      OverrideComputedStyle(SVGElement &element, const css::ComputedStyle *parentStyle) noexcept;

#pragma endregion

    KRYS_NODISCARD ConditionalProcessingAttributes *ConditionalProcessingAttributesIfExists() const noexcept
    {
      return _conditionalProcessingAttributes.get();
    }

    KRYS_NODISCARD ConditionalProcessingAttributes &
      EnsureConditionalProcessingAttributes(SVGElement &element) noexcept;
  };
}
