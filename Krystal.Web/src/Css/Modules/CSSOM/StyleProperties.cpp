#include "Krystal.Web/Css/Modules/CSSOM/StyleProperties.hpp"
#include "Krystal.Colour/Colour.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyInitialValues.hpp"
#include "Krystal.Web/Css/Modules/Cascade/PropertyShorthand.hpp"
#include "Krystal.Web/Css/Modules/Color/ColorParsing.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/ShorthandSerialiser.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/StylePropertiesInlines.hpp"
#include "Krystal.Web/Css/Modules/Fonts/FontsParsing.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SerialisationContext.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/SpecifiedType.hpp"
#include "Krystal.Web/Css/Modules/Values/Internals/ValueId.hpp"
#include "Krystal.Web/Css/Modules/Variables/PendingSubstitution.hpp"
#include "Krystal.Web/Css/Modules/Variables/Specified/CustomProperty.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include <algorithm>
#include <bitset>

namespace krys::web::css
{
  namespace
  {
    /// @brief Whether `AsText` may write @p longhand as part of @p shorthand.
    KRYS_NODISCARD constexpr bool CanSerialiseLonghandAsPartOf(PropertyId shorthand,
                                                               KRYS_MAYBE_UNUSED PropertyId longhand) noexcept
    {
      krys_debug_assert(IsShorthand(shorthand));
      krys_debug_assert(IsLonghand(longhand));
      switch (shorthand)
      {
        // Legacy shorthands are for parsing only.
        // https://drafts.csswg.org/css-cascade-5/#legacy-shorthand
        case PropertyId::GlyphOrientationVertical:
        case PropertyId::PageBreakAfter:
        case PropertyId::PageBreakBefore:
        case PropertyId::PageBreakInside:          return false;

        // text-decoration-skip-ink, its only longhand, is better supported on its own.
        case PropertyId::TextDecorationSkip:       return false;

        default:                                   return true;
      }
    }

    /// @brief The shorthands `AsText` tries for @p property's declaration, preferred first.
    KRYS_NODISCARD SmallList<PropertyId, MaxShorthandsForLonghand>
      ShorthandsToTry(const Property &property) noexcept
    {
      SmallList<PropertyId, MaxShorthandsForLonghand> shorthands;
      // A shorthand with a var() keeps its text until substitution, and only it can be written.
      if (const auto *pending = property.TryPendingSubstitution())
      {
        shorthands.push_back(pending->ShorthandPropertyId());
        return shorthands;
      }
      for (const auto &shorthand : MatchingShorthandsForLonghand(property.Id()))
      {
        if (CanSerialiseLonghandAsPartOf(shorthand.Id(), property.Id()))
        {
          shorthands.push_back(shorthand.Id());
        }
      }
      return shorthands;
    }
  }

  Maybe<Property> StyleProperties::GetProperty(PropertyId property) const noexcept
  {
    auto index = FindPropertyIndex(property);
    if (!index)
    {
      return null;
    }
    const auto &declaration = PropertyAt(*index);
    // A system font (`font: menu`) sets its longhands to its keyword, which they mustn't serialise as.
    if (declaration.IsSystemFont())
    {
      return null;
    }
    return declaration;
  }

  CSSOMString StyleProperties::GetPropertyValue(PropertyId property) const noexcept
  {
    if (IsLonghand(property))
    {
      auto declaration = GetProperty(property);
      return declaration ? declaration->CssText(DefaultSerialisationContext()) : CSSOMString();
    }
    return SerialiseShorthandValue(DefaultSerialisationContext(), *this, property).value_or(CSSOMString());
  }

  Maybe<Colour> StyleProperties::PropertyAsColor(PropertyId property) const noexcept
  {
    auto declaration = GetProperty(property);
    if (!declaration)
    {
      return null;
    }
    if (const auto *color = declaration->TryGet<css::specified::Color>())
    {
      if (auto absolute = color->GetAbsoluteColor(); absolute.IsValid())
      {
        return absolute;
      }
    }
    // Other colours, such as named ones, are parsed from their text.
    return parse_property::DeprecatedParseColorRawWithoutContext(
      declaration->CssText(DefaultSerialisationContext()));
  }

  Maybe<ValueId> StyleProperties::PropertyAsValueId(PropertyId property) const noexcept
  {
    auto declaration = GetProperty(property);
    return declaration ? Maybe<ValueId> {declaration->SerialisedValueId()} : null;
  }

  bool StyleProperties::PropertyIsImportant(PropertyId property) const noexcept
  {
    if (IsLonghand(property))
    {
      auto index = FindPropertyIndex(property);
      return index && PropertyAt(*index).IsImportant();
    }
    auto shorthand = ShorthandForProperty(property);
    krys_debug_assert(shorthand.Size());
    return std::ranges::all_of(shorthand, [&](PropertyId longhand) { return PropertyIsImportant(longhand); });
  }

  Maybe<Property> StyleProperties::GetCustomProperty(CSSOMStringView propertyName) const noexcept
  {
    auto index = FindCustomPropertyIndex(propertyName);
    return index ? Maybe<Property> {PropertyAt(*index)} : null;
  }

  CSSOMString StyleProperties::GetCustomPropertyValue(CSSOMStringView propertyName) const noexcept
  {
    auto index = FindCustomPropertyIndex(propertyName);
    return index ? PropertyAt(*index).CssText(DefaultSerialisationContext()) : CSSOMString();
  }

  bool StyleProperties::CustomPropertyIsImportant(CSSOMStringView propertyName) const noexcept
  {
    auto index = FindCustomPropertyIndex(propertyName);
    return index && PropertyAt(*index).IsImportant();
  }

  Ref<MutableStyleProperties> StyleProperties::MutableCopy() const noexcept
  {
    return AdoptRef(*new MutableStyleProperties(*this));
  }

  Ref<ImmutableStyleProperties> StyleProperties::ImmutableCopyIfNeeded() const noexcept
  {
    if (_isMutable)
    {
      return Downcast<MutableStyleProperties>(*this).ImmutableDeduplicatedCopy();
    }
    return ShareRef(const_cast<ImmutableStyleProperties &>(Downcast<ImmutableStyleProperties>(*this)));
  }

  Ref<MutableStyleProperties>
    StyleProperties::CopyProperties(Span<const PropertyId> properties) const noexcept
  {
    List<Property> copied;
    for (auto property : properties)
    {
      if (auto declaration = GetProperty(property))
      {
        copied.push_back(declaration->WithId(property));
      }
    }
    return MutableStyleProperties::Create(krys::move(copied));
  }

  CSSOMString StyleProperties::AsText(const SerialisationContext &context) const noexcept
  {
    constexpr auto shorthandCount =
      static_cast<size_t>(LastShorthandProperty) - static_cast<size_t>(FirstShorthandProperty) + 1uz;
    auto shorthandIndex = [](PropertyId shorthand)
    {
      krys_debug_assert(IsShorthand(shorthand));
      return static_cast<size_t>(shorthand) - static_cast<size_t>(FirstShorthandProperty);
    };
    // Shorthands written so far, whose longhands are then skipped, and those tried, which aren't tried again.
    std::bitset<shorthandCount> written;
    std::bitset<shorthandCount> tried;

    CSSOMString result;
    for (const auto &property : *this)
    {
      krys_debug_assert(IsLonghand(property.Id()) || property.Id() == PropertyId::Custom);

      auto name = property.Id();
      Maybe<CSSOMString> value;
      bool coveredByWrittenShorthand = false;
      for (auto shorthand : ShorthandsToTry(property))
      {
        auto index = shorthandIndex(shorthand);
        if (written[index])
        {
          coveredByWrittenShorthand = true;
          break;
        }
        if (tried[index])
        {
          continue;
        }
        tried.set(index);
        // Null when the longhands can't be written as this shorthand, such as when some aren't declared.
        value = SerialiseShorthandValue(context, *this, shorthand);
        if (value)
        {
          name = shorthand;
          written.set(index);
          break;
        }
      }
      if (coveredByWrittenShorthand)
      {
        continue;
      }

      if (!result.empty())
      {
        result.push_back(u8' ');
      }
      result.append(value ? CSSOMString(ToString(name)) : property.CssName());
      result.append(u8": ");
      result.append(value ? *value : property.CssText(context));
      if (property.IsImportant())
      {
        result.append(u8" !important");
      }
      result.push_back(u8';');
    }
    return result;
  }

  CSSOMStringAtom StyleProperties::AsTextAtom(const SerialisationContext &context) const noexcept
  {
    return CSSOMStringAtom(AsText(context));
  }

  bool StyleProperties::TraverseSubresources(
    KRYS_NOESCAPE const Func<bool(const CachedResource &)> &handler) const noexcept
  {
    return std::ranges::any_of(*this, [&](const Property &property)
                               { return property.TraverseSubresources(handler); });
  }

  bool StyleProperties::MayDependOnBaseUrl() const noexcept
  {
    return std::ranges::any_of(*this, &Property::MayDependOnBaseUrl);
  }

  bool StyleProperties::HasSameValue(const Property &property) const noexcept
  {
    auto index = FindPropertyIndex(property.Id());
    return index && PropertyAt(*index).HasSameValueAs(property);
  }

  size_t StyleProperties::AverageSizeInBytes() noexcept
  {
    // Keep this in step with ImmutableStyleProperties' storage.
    return ImmutableStyleProperties::ObjectSize(4u);
  }

  // A block is a reference count and one word of bit-fields; AverageSizeInBytes assumes as much.
  struct SameSizeAsStyleProperties : public RefCounted<SameSizeAsStyleProperties>
  {
    uint32 BitFields;
  };

  static_assert(sizeof(StyleProperties) == sizeof(SameSizeAsStyleProperties),
                "StyleProperties should stay small");
}
