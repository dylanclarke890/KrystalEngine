#include "Krystal.Web/Css/CSSOM/Property.hpp"
#include "Krystal.Core/Hashing/FastHash.hpp"
#include "Krystal.Web/Css/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Web/Css/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/UI/InternalAutoBase.hpp"
#include "Krystal.Web/Css/Values/Keywords/GlobalKeyword.hpp"
#include "Krystal.Web/Css/Values/Keywords/KeywordId.hpp"
#include "Krystal.Web/Css/Values/Traits/ComputedStyleDependencies.hpp"
#include "Krystal.Web/Css/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/Css/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Variables/VariableReference.hpp"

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
    SetKeyword(ToKeywordId(keyword));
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
    property.SetKeyword(css::KeywordId::Initial);
    property.SetImplicit(css::IsImplicit::Yes);
    return property;
  }

  Property Property::CreateSystemFont(PropertyId id, css::KeywordId font, css::IsImportant important) noexcept
  {
    krys_debug_assert(parse_property::IsSystemFontShorthand(font));
    Property property(id, Content::SystemFont, important);
    property.SetKeyword(font);
    return property;
  }

  Property::Property(const Property &other) noexcept
      : _payload(other._payload), _content(other._content), _id(other._id), _flags(other._flags),
        _shorthandIndex(other._shorthandIndex)
  {
    switch (_content)
    {
      case Content::None:
      case Content::GlobalKeyword:
      case Content::ImplicitInitial:
      case Content::SystemFont:      break;
      case Content::Specified:
      {
        if (auto *copy = VTable().Copy)
        {
          copy(_payload.data(), other._payload.data());
        }
        break;
      }
      case Content::VariableReference:   Pointer<VariableReference>()->AddRef(); break;
      case Content::PendingSubstitution: Pointer<PendingSubstitution>()->AddRef(); break;
      case Content::InternalAutoBase:    Pointer<InternalAutoBase>()->AddRef(); break;
    }
  }

  void Property::RelocateSpecified(Property &from) noexcept
  {
    if (auto *relocate = VTable().Relocate)
    {
      relocate(_payload.data(), from._payload.data());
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
        if (auto *destroy = VTable().Destroy)
        {
          destroy(_payload.data());
        }
        break;
      }
      case Content::VariableReference:   Pointer<VariableReference>()->SubRef(); break;
      case Content::PendingSubstitution: Pointer<PendingSubstitution>()->SubRef(); break;
      case Content::InternalAutoBase:    Pointer<InternalAutoBase>()->SubRef(); break;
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
    krys_debug_assert(!HasSpecified() || &VTableOfProperty(id) == &VTable());
    Property property {*this};
    property._id = id;
    property._flags = {};
    property._shorthandIndex = 0u;
    return property;
  }

  Property Property::WithValue(Ref<InternalAutoBase> value) const noexcept
  {
    Property property(_id, krys::move(value));
    property._flags = _flags;
    property._shorthandIndex = _shorthandIndex;
    return property;
  }

  KeywordId Property::Keyword() const noexcept
  {
    css::KeywordId keyword {};
    std::memcpy(&keyword, _payload.data(), sizeof(keyword));
    return keyword;
  }

  void Property::SetKeyword(css::KeywordId keyword) noexcept
  {
    std::memcpy(_payload.data(), &keyword, sizeof(keyword));
  }

  KeywordId Property::KeywordId() const noexcept
  {
    switch (_content)
    {
      case Content::GlobalKeyword:
      case Content::ImplicitInitial:
      case Content::SystemFont:      return Keyword();
      case Content::Specified:       return VTable().Keyword(Specified());
      default:                       return css::KeywordId::Invalid;
    }
  }

  KeywordId Property::SerialisedKeywordId() const noexcept
  {
    return IsImplicitInitial() ? InitialKeywordIdForLonghand(_id) : KeywordId();
  }

  Maybe<ValueNumber> Property::Number() const noexcept
  {
    return HasSpecified() ? VTable().Number(Specified()) : null;
  }

  bool Property::IsList() const noexcept
  {
    return HasSpecified() && VTable().ItemCount;
  }

  size_t Property::ItemCount() const noexcept
  {
    krys_debug_assert(IsList());
    return VTable().ItemCount(Specified());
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
    VTable().ConstructItem(item._payload.data(), Specified(), index);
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
    krys_debug_assert(IsList() && other.IsList() && &VTable() == &other.VTable());
    Property joined(_id, Content::Specified, css::IsImportant::No);
    joined._flags = _flags;
    joined._shorthandIndex = _shorthandIndex;
    VTable().ConstructJoined(joined._payload.data(), Specified(), other.Specified());
    *this = krys::move(joined);
  }

  CSSOMString Property::CssText() const noexcept
  {
    switch (_content)
    {
      case Content::None:                return {};
      case Content::GlobalKeyword:
      case Content::SystemFont:          return CSSOMString(ToString(Keyword()));
      case Content::ImplicitInitial:     return CSSOMString(InitialValueTextForLonghand(_id));
      case Content::Specified:           return VTable().CssText(Specified());
      case Content::VariableReference:   return Pointer<VariableReference>()->CssText();
      // The value is the shorthand's to serialise.
      case Content::PendingSubstitution: return {};
      case Content::InternalAutoBase:    return Pointer<InternalAutoBase>()->CssText();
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
        return &VTable() == &other.VTable() && VTable().Equals(Specified(), other.Specified());
      }
      case Content::VariableReference:
      {
        return *Pointer<VariableReference>() == *other.Pointer<VariableReference>();
      }
      case Content::PendingSubstitution:
      {
        return *Pointer<PendingSubstitution>() == *other.Pointer<PendingSubstitution>();
      }
      case Content::InternalAutoBase:
      {
        return *Pointer<InternalAutoBase>() == *other.Pointer<InternalAutoBase>();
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
        seed = CombineFastHashes(seed, CssText());
        return true;
      }
      default: return false;
    }
  }

  void Property::CollectDependencies(ComputedStyleDependencies &dependencies) const noexcept
  {
    if (HasSpecified())
    {
      VTable().CollectDependencies(Specified(), dependencies);
    }
    else if (const auto *autoBase = TryInternalAutoBase())
    {
      autoBase->Auto().CollectDependencies(dependencies);
      autoBase->Base().CollectDependencies(dependencies);
    }
  }

  bool Property::MayDependOnBaseUrl() const noexcept
  {
    if (HasSpecified())
    {
      return VTable().MayDependOnBaseUrl(Specified());
    }
    const auto *autoBase = TryInternalAutoBase();
    return autoBase && (autoBase->Auto().MayDependOnBaseUrl() || autoBase->Base().MayDependOnBaseUrl());
  }

  bool Property::TraverseSubresources(const Func<bool(const CachedResource &)> &handler) const noexcept
  {
    if (HasSpecified())
    {
      return VTable().TraverseSubresources(Specified(), handler);
    }
    const auto *autoBase = TryInternalAutoBase();
    return autoBase
           && (autoBase->Auto().TraverseSubresources(handler)
               || autoBase->Base().TraverseSubresources(handler));
  }
}
