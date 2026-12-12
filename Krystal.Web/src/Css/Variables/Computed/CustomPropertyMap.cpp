#include "Krystal.Web/Css/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include <algorithm>

namespace krys::web::css::computed
{
  namespace
  {
    // How many layers a map may sit on; copying one deeper than this copies its own properties instead.
    constexpr uint8 MaximumCustomPropertyMapDepth = 4;
    // A map with no more of its own properties than this is copied outright rather than layered on.
    constexpr size_t SmallCustomPropertyLayer = 8;
  }

  Ref<CustomPropertyMap> CustomPropertyMap::Create() noexcept
  {
    return AdoptRef(*new CustomPropertyMap);
  }

  Ref<CustomPropertyMap> CustomPropertyMap::Copy() const noexcept
  {
    auto copy = Create();
    copy->_size = _size;
    copy->_mayHaveAnimatableProperties = _mayHaveAnimatableProperties;

    // A root map with properties (usually the document's) is shared by most styles, so it's always layered
    // on. Otherwise a large layer is, while it's shallow enough.
    bool layerOnThis =
      !_own.empty()
      && (!_base || (_depth < MaximumCustomPropertyMapDepth && _own.size() > SmallCustomPropertyLayer));
    if (layerOnThis)
    {
      copy->_base = ShareRefPtr(this);
#if KRYS_DEBUG
      _isBase = true;
#endif
    }
    else
    {
      copy->_base = _base;
      copy->_own = _own;
    }
    copy->_depth = copy->_base ? copy->_base->_depth + 1 : 0;
    return copy;
  }

  const CustomProperty *CustomPropertyMap::Get(const CSSOMStringAtom &name) const noexcept
  {
    for (const auto *layer = this; layer; layer = layer->_base.get())
    {
      if (auto it = layer->_own.find(name); it != layer->_own.end())
      {
        return it->second.get();
      }
    }
    return nullptr;
  }

  void CustomPropertyMap::Set(const CSSOMStringAtom &name, Ref<const CustomProperty> value) noexcept
  {
#if KRYS_DEBUG
    krys_debug_assert(!_isBase);
#endif
    krys_debug_assert(
      [&]
      {
        const auto *current = Get(name);
        return !current || *current != *value;
      }());

    _mayHaveAnimatableProperties = _mayHaveAnimatableProperties || value->IsAnimatable();
    bool isNewName = !Get(name);
    _own.insert_or_assign(name, krys::move(value));
    if (isNewName)
    {
      ++_size;
    }
  }

  bool CustomPropertyMap::operator==(const CustomPropertyMap &other) const noexcept
  {
    if (this == &other)
    {
      return true;
    }
    if (_size != other._size)
    {
      return false;
    }

    // Over a shared base, only the own properties can differ: a layer never repeats its base's values.
    if (_base == other._base)
    {
      if (_own.size() != other._own.size())
      {
        return false;
      }
      for (const auto &[name, value] : _own)
      {
        auto it = other._own.find(name);
        if (it == other._own.end() || *value != *it->second)
        {
          return false;
        }
      }
      return true;
    }

    // As the sizes match, every name here being in the other with an equal value makes them equal.
    bool equal = true;
    Visit(
      [&](const CSSOMStringAtom &name, const CustomProperty &value)
      {
        const auto *otherValue = other.Get(name);
        equal = otherValue && *otherValue == value;
        return equal ? IterationStatus::Continue : IterationStatus::Done;
      });
    return equal;
  }

  template <typename TVisitor>
  void CustomPropertyMap::Visit(const TVisitor &visitor) const noexcept
  {
    // Visits each layer from the top, skipping names a layer above has set.
    SmallList<const CustomPropertyMap *, MaximumCustomPropertyMapDepth + 1> above;
    for (const auto *layer = this; layer; layer = layer->_base.get())
    {
      for (const auto &[name, value] : layer->_own)
      {
        bool hidden =
          std::ranges::any_of(above, [&](const auto *upper) { return upper->_own.contains(name); });
        if (!hidden && visitor(name, *value) == IterationStatus::Done)
        {
          return;
        }
      }
      above.push_back(layer);
    }
  }

  void CustomPropertyMap::ForEach(const Visitor &visitor) const noexcept
  {
    Visit(visitor);
  }

  CSSOMStringAtom CustomPropertyMap::NameAt(uint32 index) const noexcept
  {
    CSSOMStringAtom result = null;
    Visit(
      [&](const CSSOMStringAtom &name, const CustomProperty &)
      {
        if (index-- == 0)
        {
          result = name;
          return IterationStatus::Done;
        }
        return IterationStatus::Continue;
      });
    return result;
  }
}
