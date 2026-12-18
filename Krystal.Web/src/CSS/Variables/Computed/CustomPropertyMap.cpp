#include "Krystal.Web/CSS/Variables/Computed/CustomPropertyMap.hpp"
#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Containers/HashMap.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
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

  struct CustomPropertyMap::Layer final : RefCounted<Layer>
  {
    RefPtr<const Layer> Base;
    // The properties set on this layer, each of which hides its name in the layers below.
    HashMap<CSSOMStringAtom, Ref<const CustomProperty>> Own;
    // The number of distinct names over every layer.
    uint32 Size {0};
    // The number of layers below this one.
    uint8 Depth {0};
    bool MayHaveAnimatableProperties {false};

    /// @brief A layer with @p other's properties, to change without changing it.
    KRYS_NODISCARD static Ref<Layer> CreateFrom(const Layer &other) noexcept
    {
      auto layer = AdoptRef(*new Layer);
      layer->Size = other.Size;
      layer->MayHaveAnimatableProperties = other.MayHaveAnimatableProperties;

      // A root layer (usually the document's) is shared by most styles, so it's always layered on. Otherwise
      // a large one is, while it's shallow enough.
      if (!other.Base
          || (other.Depth < MaximumCustomPropertyMapDepth && other.Own.size() > SmallCustomPropertyLayer))
      {
        layer->Base = ShareRefPtr(&other);
      }
      else
      {
        layer->Base = other.Base;
        layer->Own = other.Own;
      }
      layer->Depth = layer->Base->Depth + 1;
      return layer;
    }
  };

  CustomPropertyMap::CustomPropertyMap() noexcept = default;

  CustomPropertyMap::CustomPropertyMap(const CustomPropertyMap &) noexcept = default;

  CustomPropertyMap &CustomPropertyMap::operator=(const CustomPropertyMap &) noexcept = default;

  CustomPropertyMap::CustomPropertyMap(CustomPropertyMap &&) noexcept = default;

  CustomPropertyMap &CustomPropertyMap::operator=(CustomPropertyMap &&) noexcept = default;

  CustomPropertyMap::~CustomPropertyMap() noexcept = default;

  uint32 CustomPropertyMap::Size() const noexcept
  {
    return _top ? _top->Size : 0;
  }

  bool CustomPropertyMap::MayHaveAnimatableProperties() const noexcept
  {
    return _top && _top->MayHaveAnimatableProperties;
  }

  const CustomProperty *CustomPropertyMap::Get(const CSSOMStringAtom &name) const noexcept
  {
    for (const Layer *layer = _top.get(); layer; layer = layer->Base.get())
    {
      if (auto it = layer->Own.find(name); it != layer->Own.end())
      {
        return it->second.get();
      }
    }
    return nullptr;
  }

  void CustomPropertyMap::Set(const CSSOMStringAtom &name, Ref<const CustomProperty> value) noexcept
  {
    const auto *current = Get(name);
    krys_debug_assert(!current || *current != *value);
    bool isNewName = !current;

    if (!_top)
    {
      _top = AdoptRef(*new Layer);
    }
    else if (!_top->HasOneRef())
    {
      // Another map shares the layer, or has one over it.
      _top = Layer::CreateFrom(*_top);
    }

    _top->MayHaveAnimatableProperties = _top->MayHaveAnimatableProperties || value->IsAnimatable();
    _top->Own.insert_or_assign(name, krys::move(value));
    if (isNewName)
    {
      ++_top->Size;
    }
  }

  bool CustomPropertyMap::operator==(const CustomPropertyMap &other) const noexcept
  {
    if (_top == other._top)
    {
      return true;
    }
    if (!_top || !other._top || _top->Size != other._top->Size)
    {
      return false;
    }

    // Over a shared base, only the own properties can differ: a layer never repeats its base's values.
    if (_top->Base == other._top->Base)
    {
      if (_top->Own.size() != other._top->Own.size())
      {
        return false;
      }
      for (const auto &[name, value] : _top->Own)
      {
        auto it = other._top->Own.find(name);
        if (it == other._top->Own.end() || *value != *it->second)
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
    SmallList<const Layer *, MaximumCustomPropertyMapDepth + 1> above;
    for (const Layer *layer = _top.get(); layer; layer = layer->Base.get())
    {
      for (const auto &[name, value] : layer->Own)
      {
        bool hidden =
          std::ranges::any_of(above, [&](const auto *upper) { return upper->Own.contains(name); });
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
