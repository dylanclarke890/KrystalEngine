#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/UI/InternalAutoBase.hpp"
#include "Krystal.Web/Css/Modules/Values/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Modules/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/Css/Modules/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Modules/Variables/VariableReference.hpp"
#include "Krystal.Web/Css/Values/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Values/SerialisationContext.hpp"
#include "Krystal.Web/Css/Values/ValueId.hpp"

namespace krys::web::css
{
  Property::Property(PropertyId id, Content content, css::IsImportant important) noexcept
      : _content(content), _id(id)
  {
    krys_debug_assert(id != PropertyId::Invalid);
    krys_debug_assert_msg(!IsShorthand(id), "a declaration is of a longhand");
    SetImportant(important);
  }

  Property::Property(PropertyId id, GlobalKeyword keyword, css::IsImportant important) noexcept
      : Property(id, Content::GlobalKeyword, important)
  {
    SetKeyword(ToValueId(keyword));
  }

  Property::Property(PropertyId id, Ref<VariableReference> value, css::IsImportant important) noexcept
      : Property(id, Content::VariableReference, important)
  {
    SetPointer(value.release());
  }

  Property::Property(PropertyId id, Ref<PendingSubstitution> value, css::IsImportant important) noexcept
      : Property(id, Content::PendingSubstitution, important)
  {
    SetPointer(value.release());
  }

  Property::Property(PropertyId id, Ref<InternalAutoBase> value, css::IsImportant important) noexcept
      : Property(id, Content::InternalAutoBase, important)
  {
    SetPointer(value.release());
  }

  Property Property::CreateImplicitInitial(PropertyId id, css::IsImportant important) noexcept
  {
    Property property(id, Content::ImplicitInitial, important);
    property.SetKeyword(css::ValueId::Initial);
    property.SetImplicit(css::IsImplicit::Yes);
    return property;
  }

  Property Property::CreateSystemFont(PropertyId id, css::ValueId font, css::IsImportant important) noexcept
  {
    krys_debug_assert(parse_property::IsSystemFontShorthand(font));
    Property property(id, Content::SystemFont, important);
    property.SetKeyword(font);
    return property;
  }

  Property::Property(const Property &other) noexcept
  {
    std::memcpy(static_cast<void *>(this), static_cast<const void *>(&other), sizeof(Property));
    switch (_content)
    {
      case Content::None:
      case Content::GlobalKeyword:
      case Content::ImplicitInitial:
      case Content::SystemFont:      break;
      case Content::Specified:
      {
        const auto &operations = Operations();
        if (operations.IsBoxed)
        {
          ++SpecifiedStorage::HeaderOf(_payload.data()).RefCount;
        }
        else if (operations.Copy)
        {
          operations.Copy(_payload.data(), other._payload.data());
        }
        break;
      }
      case Content::VariableReference:   Pointer<css::VariableReference>()->AddRef(); break;
      case Content::PendingSubstitution: Pointer<css::PendingSubstitution>()->AddRef(); break;
      case Content::InternalAutoBase:    Pointer<css::InternalAutoBase>()->AddRef(); break;
    }
  }

  void Property::DestroyContent() noexcept
  {
    switch (_content)
    {
      case Content::None:
      case Content::GlobalKeyword:
      case Content::ImplicitInitial:
      case Content::SystemFont:      break;
      case Content::Specified:
      {
        const auto &operations = Operations();
        if (operations.IsBoxed)
        {
          const auto &header = SpecifiedStorage::HeaderOf(_payload.data());
          krys_debug_assert(header.RefCount > 0u);
          if (--header.RefCount == 0u)
          {
            operations.DeleteBox(header);
          }
        }
        else if (operations.Destroy)
        {
          operations.Destroy(_payload.data());
        }
        break;
      }
      case Content::VariableReference:   Pointer<css::VariableReference>()->SubRef(); break;
      case Content::PendingSubstitution: Pointer<css::PendingSubstitution>()->SubRef(); break;
      case Content::InternalAutoBase:    Pointer<css::InternalAutoBase>()->SubRef(); break;
    }
    _content = Content::None;
  }

  CSSOMString Property::CssName() const noexcept
  {
    if (_id == PropertyId::Custom)
    {
      return Get<specified::CustomProperty>().Name.ToString();
    }
    return CSSOMString(ToString(_id));
  }

  PropertyId Property::ShorthandId() const noexcept
  {
    if (!IsSetFromShorthand())
    {
      return PropertyId::Invalid;
    }
    auto shorthands = MatchingShorthandsForLonghand(_id);
    krys_debug_assert(_shorthandIndex < shorthands.size());
    return shorthands[_shorthandIndex].Id();
  }

  Property Property::WithId(PropertyId id) const noexcept
  {
    krys_debug_assert(!HasSpecified() || &OperationsOfProperty(id) == &Operations());
    Property property {*this};
    property._id = id;
    property._flags = {};
    property._shorthandIndex = 0u;
    return property;
  }

  Property Property::WithValue(Ref<css::InternalAutoBase> value) const noexcept
  {
    Property property(_id, krys::move(value));
    property._flags = _flags;
    property._shorthandIndex = _shorthandIndex;
    return property;
  }

  css::ValueId Property::Keyword() const noexcept
  {
    css::ValueId keyword {};
    std::memcpy(&keyword, _payload.data(), sizeof(keyword));
    return keyword;
  }

  void Property::SetKeyword(css::ValueId keyword) noexcept
  {
    std::memcpy(_payload.data(), &keyword, sizeof(keyword));
  }

  css::ValueId Property::ValueId() const noexcept
  {
    switch (_content)
    {
      case Content::GlobalKeyword:
      case Content::ImplicitInitial:
      case Content::SystemFont:      return Keyword();
      case Content::Specified:       return Operations().Keyword(Specified());
      default:                       return css::ValueId::Invalid;
    }
  }

  css::ValueId Property::SerialisedValueId() const noexcept
  {
    return IsImplicitInitial() ? InitialValueIdForLonghand(_id) : ValueId();
  }

  Maybe<ValueNumber> Property::Number() const noexcept
  {
    return HasSpecified() ? Operations().Number(Specified()) : null;
  }

  bool Property::IsList() const noexcept
  {
    return HasSpecified() && Operations().ItemCount;
  }

  size_t Property::ItemCount() const noexcept
  {
    krys_debug_assert(IsList());
    return Operations().ItemCount(Specified());
  }

  Property Property::Item(size_t index) const noexcept
  {
    krys_debug_assert(index < ItemCount());
    if (ItemCount() == 1uz)
    {
      return *this;
    }
    Property item(_id, Content::Specified, css::IsImportant::No);
    item._flags = _flags;
    item._shorthandIndex = _shorthandIndex;
    Operations().ConstructItem(item._payload.data(), Specified(), index);
    return item;
  }

  SmallList<Property, 2uz> Property::Items() const noexcept
  {
    SmallList<Property, 2uz> items;
    if (!IsList())
    {
      items.push_back(*this);
      return items;
    }
    for (auto i = 0uz; i < ItemCount(); ++i)
    {
      items.push_back(Item(i));
    }
    return items;
  }

  void Property::AppendItems(const Property &other) noexcept
  {
    krys_debug_assert(IsList() && other.IsList() && &Operations() == &other.Operations());
    Property joined(_id, Content::Specified, css::IsImportant::No);
    joined._flags = _flags;
    joined._shorthandIndex = _shorthandIndex;
    Operations().ConstructJoined(joined._payload.data(), Specified(), other.Specified());
    *this = krys::move(joined);
  }

  CSSOMString Property::CssText(const SerialisationContext &context) const noexcept
  {
    switch (_content)
    {
      case Content::None:                return {};
      case Content::GlobalKeyword:
      case Content::SystemFont:          return CSSOMString(ToString(Keyword()));
      case Content::ImplicitInitial:     return CSSOMString(InitialValueTextForLonghand(_id));
      case Content::Specified:           return Operations().CssText(Specified(), context);
      case Content::VariableReference:   return Pointer<css::VariableReference>()->CssText(context);
      // The value is the shorthand's to serialise.
      case Content::PendingSubstitution: return {};
      case Content::InternalAutoBase:    return Pointer<css::InternalAutoBase>()->CssText(context);
    }
    krys_unreachable();
  }

  bool Property::HasSameValueAs(const Property &other) const noexcept
  {
    if (IsGlobalKeyword() && other.IsGlobalKeyword())
    {
      return Keyword() == other.Keyword();
    }
    if (_content != other._content)
    {
      return false;
    }
    switch (_content)
    {
      case Content::None:            return true;
      case Content::GlobalKeyword:
      case Content::ImplicitInitial:
      case Content::SystemFont:      return Keyword() == other.Keyword();
      case Content::Specified:
      {
        return &Operations() == &other.Operations() && Operations().Equals(Specified(), other.Specified());
      }
      case Content::VariableReference:
      {
        return *Pointer<css::VariableReference>() == *other.Pointer<css::VariableReference>();
      }
      case Content::PendingSubstitution:
      {
        return *Pointer<css::PendingSubstitution>() == *other.Pointer<css::PendingSubstitution>();
      }
      case Content::InternalAutoBase:
      {
        return *Pointer<css::InternalAutoBase>() == *other.Pointer<css::InternalAutoBase>();
      }
    }
    krys_unreachable();
  }

  bool Property::AddHash(size_t &seed) const noexcept
  {
    seed = CombineFastHashes(seed, _id, IsImportant());
    switch (_content)
    {
      case Content::GlobalKeyword:
      case Content::ImplicitInitial:
      case Content::SystemFont:
      {
        seed = CombineFastHashes(seed, Keyword());
        return true;
      }
      case Content::Specified:
      {
        if (_id == PropertyId::Custom)
        {
          return false;
        }
        // Equal values have the same serialisation.
        seed = CombineFastHashes(seed, CssText(DefaultSerialisationContext()));
        return true;
      }
      default: return false;
    }
  }

  void Property::CollectComputedStyleDependencies(ComputedStyleDependencies &dependencies) const noexcept
  {
    if (HasSpecified())
    {
      Operations().CollectComputedStyleDependencies(Specified(), dependencies);
    }
    else if (const auto *autoBase = TryInternalAutoBase())
    {
      autoBase->Auto().CollectComputedStyleDependencies(dependencies);
      autoBase->Base().CollectComputedStyleDependencies(dependencies);
    }
  }

  bool Property::MayDependOnBaseUrl() const noexcept
  {
    if (HasSpecified())
    {
      return Operations().MayDependOnBaseUrl(Specified());
    }
    const auto *autoBase = TryInternalAutoBase();
    return autoBase && (autoBase->Auto().MayDependOnBaseUrl() || autoBase->Base().MayDependOnBaseUrl());
  }

  bool Property::TraverseSubresources(const Func<bool(const CachedResource &)> &handler) const noexcept
  {
    if (HasSpecified())
    {
      return Operations().TraverseSubresources(Specified(), handler);
    }
    const auto *autoBase = TryInternalAutoBase();
    return autoBase
           && (autoBase->Auto().TraverseSubresources(handler)
               || autoBase->Base().TraverseSubresources(handler));
  }
}
