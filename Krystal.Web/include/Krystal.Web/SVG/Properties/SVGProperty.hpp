#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Enum.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/DOM/Types/DOMString.hpp"
#include "Krystal.Web/SVG/Properties/SVGPropertyOwner.hpp"

namespace krys::web
{
  /// @brief Whether script can change an SVG DOM value: `animVal`s are read only.
  /// @see https://svgwg.org/svg2-draft/types.html#ReflectingAttributes
  enum class SVGPropertyAccess : uint8
  {
    ReadWrite,
    ReadOnly,
  };

  consteval SVGPropertyAccess MaxEnumValue(SVGPropertyAccess) noexcept
  {
    return SVGPropertyAccess::ReadOnly;
  }

  /// @brief Whether a value changed since its attribute was last reserialised from it.
  enum class SVGPropertyState : uint8
  {
    Clean,
    Dirty,
  };

  consteval SVGPropertyState MaxEnumValue(SVGPropertyState) noexcept
  {
    return SVGPropertyState::Dirty;
  }

  /// @brief A value the SVG DOM exposes (`SVGLength`, `SVGNumberList`, ...): detached, or attached to the
  /// owner whose attribute (or part of one) it reflects, which it tells of its changes.
  /// @see https://svgwg.org/svg2-draft/types.html#SynchronizingReflectedValues
  class SVGProperty : public RefCounted<SVGProperty>
  {
  protected:
    SVGPropertyOwner *_owner {nullptr};
    SVGPropertyAccess _access {SVGPropertyAccess::ReadWrite};
    SVGPropertyState _state {SVGPropertyState::Clean};

    explicit SVGProperty(SVGPropertyOwner *owner = nullptr,
                         SVGPropertyAccess access = SVGPropertyAccess::ReadWrite) noexcept
        : _owner(owner), _access(access)
    {
    }

  public:
    virtual ~SVGProperty() noexcept = default;

    KRYS_NODISCARD bool IsAttached() const noexcept
    {
      return _owner;
    }

    /// @brief Attaches a detached value to @p owner.
    virtual void Attach(SVGPropertyOwner *owner, SVGPropertyAccess access) noexcept
    {
      krys_assert(!_owner && _state == SVGPropertyState::Clean);
      _owner = owner;
      _access = access;
    }

    /// @brief Detaches the value from its owner, making it writable.
    virtual void Detach() noexcept
    {
      _owner = nullptr;
      _access = SVGPropertyAccess::ReadWrite;
      _state = SVGPropertyState::Clean;
    }

    /// @brief Changes the access of a value already attached to @p owner.
    void Reattach(KRYS_MAYBE_UNUSED SVGPropertyOwner *owner, SVGPropertyAccess access) noexcept
    {
      krys_assert(owner == _owner);
      _access = access;
      _state = SVGPropertyState::Clean;
    }

    /// @brief The element whose attribute the value reflects; its associated element.
    KRYS_NODISCARD const SVGElement *ContextElement() const noexcept
    {
      return _owner ? _owner->AttributeContextElement() : nullptr;
    }

    /// @brief Tells the owner the value changed, so it reserialises the attribute.
    void CommitChange() noexcept
    {
      if (_owner)
      {
        _owner->CommitPropertyChange(this);
      }
    }

    KRYS_NODISCARD SVGPropertyAccess Access() const noexcept
    {
      return _access;
    }

    KRYS_NODISCARD bool IsReadOnly() const noexcept
    {
      return _access == SVGPropertyAccess::ReadOnly;
    }

    KRYS_NODISCARD bool IsDirty() const noexcept
    {
      return _state == SVGPropertyState::Dirty;
    }

    void SetDirty() noexcept
    {
      _state = SVGPropertyState::Dirty;
    }

    /// @brief The attribute's new value, once after each change; null if it hasn't changed.
    Maybe<DOMString> Synchronize() noexcept
    {
      if (std::exchange(_state, SVGPropertyState::Clean) == SVGPropertyState::Clean)
      {
        return null;
      }
      return ValueAsString();
    }

    /// @brief The value serialised as its attribute's value.
    KRYS_NODISCARD virtual DOMString ValueAsString() const noexcept
    {
      return {};
    }
  };
}
