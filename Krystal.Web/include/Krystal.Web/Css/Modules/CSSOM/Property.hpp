#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Containers/Array.hpp"
#include "Krystal.Core/Containers/SmallList.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/IsImplicit.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/IsImportant.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/PropertyFlag.hpp"
#include "Krystal.Web/Css/Properties/PropertyId.hpp"
#include "Krystal.Web/Css/Values/SpecifiedStorage.hpp"
#include "Krystal.Web/Css/Values/ValueNumber.hpp"
#include <cstring>

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  class InternalAutoBase;
  class PendingSubstitution;
  class VariableReference;

  struct ComputedStyleDependencies;
  struct SerialisationContext;

  enum class GlobalKeyword : uint8;
  enum class ValueId : uint16;

  /// @brief A declaration of a longhand property: which one, its flags and its value.
  /// @details The value is of the property's own specified type (`PropertySpecified<Id>`), which the
  /// property's id identifies, so no tag is needed: a small value is held in place, and a larger one is in a
  /// box that copies of the declaration share. A declaration may instead hold what stands in for a value of
  /// any property: a CSS-wide keyword, a system font, or `var()` references that haven't been substituted.
  /// @see https://drafts.csswg.org/cssom-1/#css-declaration
  class Property
  {
  private:
    /// @brief What the payload holds.
    enum class Content : uint8
    {
      /// @brief Nothing: the declaration was moved from.
      None,
      GlobalKeyword,
      /// @brief The `initial` of a longhand that its shorthand left out.
      ImplicitInitial,
      /// @brief The system font that a `font` shorthand such as `font: caption` leaves in its longhands.
      SystemFont,
      /// @brief A value of the property's specified type. This and those below own what they hold.
      Specified,
      VariableReference,
      PendingSubstitution,
      InternalAutoBase,
    };

    /// @brief The value. The rest of the declaration is where the tail padding of a number and its unit would
    /// be, which is why nothing may write a value here through its own type.
    alignas(8) Array<std::byte, SpecifiedStorage::InlineSize> _payload {};
    Content _content {Content::None};
    PropertyId _id {PropertyId::Invalid};
    PropertyFlags _flags;
    /// @brief Which of `MatchingShorthandsForLonghand(_id)` set the property, if one did.
    uint8 _shorthandIndex {0u};

    Property(PropertyId id, Content content, css::IsImportant important) noexcept;

  public:
    /// @brief A declaration of @p value.
    /// @pre @p value is of @p id's specified type.
    template <typename T>
    Property(PropertyId id, T value, css::IsImportant important = css::IsImportant::No) noexcept
        : Property(id, Content::Specified, important)
    {
      static_assert(!IsSpecializationOf<T, std::optional>, "use Property::Create");
      krys_debug_assert(&OperationsOfProperty(id) == &SpecifiedType<T>::Operations);
      SpecifiedStorage::Construct<T>(_payload.data(), krys::move(value));
    }

    Property(PropertyId id, GlobalKeyword keyword,
             css::IsImportant important = css::IsImportant::No) noexcept;

    Property(PropertyId id, Ref<VariableReference> value,
             css::IsImportant important = css::IsImportant::No) noexcept;

    Property(PropertyId id, Ref<PendingSubstitution> value,
             css::IsImportant important = css::IsImportant::No) noexcept;

    Property(PropertyId id, Ref<InternalAutoBase> value,
             css::IsImportant important = css::IsImportant::No) noexcept;

    /// @brief The declaration of a longhand that its shorthand left out, which is `initial`.
    KRYS_NODISCARD static Property
      CreateImplicitInitial(PropertyId id, css::IsImportant important = css::IsImportant::No) noexcept;

    /// @brief The declaration a `font` shorthand naming a system font leaves in longhand @p id.
    /// @pre @p font names a system font.
    KRYS_NODISCARD static Property
      CreateSystemFont(PropertyId id, css::ValueId font,
                       css::IsImportant important = css::IsImportant::No) noexcept;

    /// @brief A declaration of @p value, or null if there isn't one, such as when it didn't parse.
    template <typename T>
    KRYS_NODISCARD static Maybe<Property> Create(PropertyId id, Maybe<T> value) noexcept
    {
      if (!value)
      {
        return null;
      }
      return Property(id, krys::move(*value));
    }

    Property(const Property &other) noexcept;

    Property(Property &&other) noexcept
    {
      std::memcpy(static_cast<void *>(this), static_cast<const void *>(&other), sizeof(Property));
      other._content = Content::None;
    }

    Property &operator=(const Property &other) noexcept
    {
      Property copy {other};
      swap(*this, copy);
      return *this;
    }

    Property &operator=(Property &&other) noexcept
    {
      Property moved {krys::move(other)};
      swap(*this, moved);
      return *this;
    }

    ~Property() noexcept
    {
      if (_content >= Content::Specified)
      {
        DestroyContent();
      }
    }

    friend void swap(Property &a, Property &b) noexcept
    {
      Array<std::byte, 16uz> bytes;
      std::memcpy(bytes.data(), static_cast<const void *>(&a), sizeof(Property));
      std::memcpy(static_cast<void *>(&a), static_cast<const void *>(&b), sizeof(Property));
      std::memcpy(static_cast<void *>(&b), bytes.data(), sizeof(Property));
    }

    // The declaration.

    /// @brief The property, or `PropertyId::Custom` for a custom property.
    KRYS_NODISCARD PropertyId Id() const noexcept
    {
      return _id;
    }

    /// @brief The property's name, a custom property's included.
    KRYS_NODISCARD CSSOMString CssName() const noexcept;

    /// @brief The shorthand that set the property, or `PropertyId::Invalid` if it was set directly.
    KRYS_NODISCARD PropertyId ShorthandId() const noexcept;

    /// @brief Whether the declaration is `!important`.
    KRYS_NODISCARD bool IsImportant() const noexcept
    {
      return _flags.contains(PropertyFlag::Important);
    }

    /// @brief Whether a shorthand set the property without its value being written.
    KRYS_NODISCARD bool IsImplicit() const noexcept
    {
      return _flags.contains(PropertyFlag::Implicit);
    }

    KRYS_NODISCARD bool IsSetFromShorthand() const noexcept
    {
      return _flags.contains(PropertyFlag::SetFromShorthand);
    }

    void SetImportant(css::IsImportant important) noexcept
    {
      _flags.Set(PropertyFlag::Important, important == css::IsImportant::Yes);
    }

    void SetImplicit(css::IsImplicit implicit) noexcept
    {
      _flags.Set(PropertyFlag::Implicit, implicit == css::IsImplicit::Yes);
    }

    /// @brief Records that a shorthand set the property.
    /// @param index Which of `MatchingShorthandsForLonghand(Id())` it was.
    void SetShorthandIndex(uint8 index) noexcept
    {
      _flags.Add(PropertyFlag::SetFromShorthand);
      _shorthandIndex = index;
    }

    /// @brief The same value declared for @p id, without this declaration's flags.
    /// @pre @p id's specified type is this property's.
    KRYS_NODISCARD Property WithId(PropertyId id) const noexcept;

    /// @brief This declaration with @p value instead of its own.
    KRYS_NODISCARD Property WithValue(Ref<InternalAutoBase> value) const noexcept;

    // What stands in for a value.

    /// @brief Whether this is the `initial` of a longhand that its shorthand left out.
    KRYS_NODISCARD bool IsImplicitInitial() const noexcept
    {
      return _content == Content::ImplicitInitial;
    }

    /// @brief Whether the value is a CSS-wide keyword, such as `inherit`, implicit or not.
    KRYS_NODISCARD bool IsGlobalKeyword() const noexcept
    {
      return _content == Content::GlobalKeyword || _content == Content::ImplicitInitial;
    }

    /// @brief Whether this is a longhand of a `font` shorthand that names a system font.
    KRYS_NODISCARD bool IsSystemFont() const noexcept
    {
      return _content == Content::SystemFont;
    }

    /// @brief Whether this is a `var()` reference, or a longhand waiting for its shorthand's.
    KRYS_NODISCARD bool HasVariableReferences() const noexcept
    {
      return _content == Content::VariableReference || _content == Content::PendingSubstitution;
    }

    /// @brief The value before substitution, if it was written for this property and has references.
    KRYS_NODISCARD const VariableReference *TryVariableReference() const noexcept
    {
      return _content == Content::VariableReference ? Pointer<VariableReference>() : nullptr;
    }

    /// @brief The shorthand's value before substitution, if this is a longhand waiting for it.
    KRYS_NODISCARD const PendingSubstitution *TryPendingSubstitution() const noexcept
    {
      return _content == Content::PendingSubstitution ? Pointer<PendingSubstitution>() : nullptr;
    }

    KRYS_NODISCARD const InternalAutoBase *TryInternalAutoBase() const noexcept
    {
      return _content == Content::InternalAutoBase ? Pointer<InternalAutoBase>() : nullptr;
    }

    // The specified value.

    /// @brief Whether the value is of the property's specified type.
    KRYS_NODISCARD bool HasSpecified() const noexcept
    {
      return _content == Content::Specified;
    }

    /// @brief The specified value, if there is one and it's a @p T; otherwise null.
    template <typename T>
    KRYS_NODISCARD const T *TryGet() const noexcept KRYS_LIFETIME_BOUND
    {
      return HasSpecified() && &Operations() == &SpecifiedType<T>::Operations
               ? &SpecifiedStorage::Get<T>(_payload.data())
               : nullptr;
    }

    /// @pre There is a specified value and it's a @p T.
    template <typename T>
    KRYS_NODISCARD const T &Get() const noexcept KRYS_LIFETIME_BOUND
    {
      krys_debug_assert(HasSpecified() && &Operations() == &SpecifiedType<T>::Operations);
      return SpecifiedStorage::Get<T>(_payload.data());
    }

    /// @brief The keyword the value is, if it's only a keyword; otherwise `ValueId::Invalid`.
    KRYS_NODISCARD css::ValueId ValueId() const noexcept;

    /// @brief As `ValueId`, but the property's initial keyword for an implicit initial value.
    KRYS_NODISCARD css::ValueId SerialisedValueId() const noexcept;

    /// @brief Whether the value is only a keyword.
    KRYS_NODISCARD bool IsValueId() const noexcept
    {
      return ValueId() != css::ValueId {};
    }

    /// @brief The number or `calc()` the value is, if it's only that; otherwise null.
    KRYS_NODISCARD Maybe<ValueNumber> Number() const noexcept;

    // Lists, such as a `background-image`'s layers.

    /// @brief Whether the value is a list that is read an item at a time.
    KRYS_NODISCARD bool IsList() const noexcept;

    /// @pre The value is a list.
    KRYS_NODISCARD size_t ItemCount() const noexcept;

    /// @brief This declaration with only the item at @p index.
    /// @pre The value is a list.
    KRYS_NODISCARD Property Item(size_t index) const noexcept;

    /// @brief This declaration with each of the list's items, or only this one if the value isn't a list.
    KRYS_NODISCARD SmallList<Property, 2uz> Items() const noexcept;

    /// @brief Adds the items of @p other to this list.
    /// @pre Both values are lists, of the same type.
    void AppendItems(const Property &other) noexcept;

    // Serialisation, comparison and hashing.

    /// @brief The value serialised, an implicit initial one as the property's initial value.
    /// @see https://www.w3.org/TR/cssom-1/#serialize-a-css-value
    KRYS_NODISCARD CSSOMString CssText(const SerialisationContext &context) const noexcept;

    /// @brief Whether the values are equal, whatever the declarations' flags.
    KRYS_NODISCARD bool HasSameValueAs(const Property &other) const noexcept;

    KRYS_NODISCARD bool operator==(const Property &other) const noexcept
    {
      return _id == other._id && _flags == other._flags && _shorthandIndex == other._shorthandIndex
             && HasSameValueAs(other);
    }

    /// @brief Adds the declaration to @p seed, for deduplicating declaration blocks.
    /// @return False if it can't be hashed, as one with `var()` references can't.
    KRYS_NODISCARD bool AddHash(size_t &seed) const noexcept;

    // What computing the value needs.

    /// @brief Adds the properties and environment the value needs to be computed, such as `font-size` for
    /// `em`.
    void CollectComputedStyleDependencies(ComputedStyleDependencies &dependencies) const noexcept;

    /// @brief Whether the value holds a URL that would resolve differently against another base URL.
    KRYS_NODISCARD bool MayDependOnBaseUrl() const noexcept;

    /// @brief Calls @p handler with each loaded resource the value uses, until it returns true.
    /// @return True if @p handler did.
    KRYS_NODISCARD bool
      TraverseSubresources(const Func<bool(const CachedResource &)> &handler) const noexcept;

  private:
    KRYS_NODISCARD const SpecifiedOperations &Operations() const noexcept
    {
      return OperationsOfProperty(_id);
    }

    /// @brief The specified value's address, for `SpecifiedOperations`.
    KRYS_NODISCARD const void *Specified() const noexcept
    {
      return SpecifiedStorage::Data(Operations(), _payload.data());
    }

    /// @brief The reference counted object held instead of a specified value.
    template <typename T>
    KRYS_NODISCARD const T *Pointer() const noexcept
    {
      const T *pointer = nullptr;
      std::memcpy(static_cast<void *>(&pointer), _payload.data(), sizeof(pointer));
      return pointer;
    }

    void SetPointer(const void *pointer) noexcept
    {
      std::memcpy(_payload.data(), static_cast<const void *>(&pointer), sizeof(pointer));
    }

    /// @brief The keyword held instead of a specified value.
    KRYS_NODISCARD css::ValueId Keyword() const noexcept;

    void SetKeyword(css::ValueId keyword) noexcept;

    void DestroyContent() noexcept;
  };

  static_assert(sizeof(Property) == 16uz, "a declaration should stay small");
}
