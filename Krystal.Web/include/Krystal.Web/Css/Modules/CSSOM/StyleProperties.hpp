#pragma once

#include "Krystal.Core/Containers/Span.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/CSSOMString.hpp"
#include "Krystal.Web/Css/Modules/CSSOM/Property.hpp"

namespace krys
{
  class Colour;
}

namespace krys::web
{
  class CachedResource;
}

namespace krys::web::css
{
  class ImmutableStyleProperties;
  class MutableStyleProperties;

  struct SerialisationContext;

  enum class ParserMode : uint8;
  enum class ValueId : uint16;

  /// @brief A declaration block: an ordered list of longhand and custom property declarations. It's either
  /// mutable (`MutableStyleProperties`) or a compact immutable copy that rules share
  /// (`ImmutableStyleProperties`); this base dispatches to whichever it is.
  /// @see https://drafts.csswg.org/cssom-1/#css-declaration-block
  class StyleProperties : public RefCounted<StyleProperties>
  {
  protected:
    uint32 _parserMode : 3;
    mutable uint32 _isMutable : 1 {true};
    /// @brief An immutable block's declaration count; its storage follows the object.
    uint32 _arraySize : 28 {0u};

    inline explicit StyleProperties(css::ParserMode mode) noexcept;

    inline StyleProperties(css::ParserMode mode, uint32 immutableArraySize) noexcept;

  public:
    /// @brief Releases a reference, deleting the object as its subclass when it was the last.
    inline void SubRef() const noexcept;

    /// @brief The number of declarations.
    KRYS_NODISCARD inline uint32 size() const noexcept;

    KRYS_NODISCARD inline bool empty() const noexcept;

    KRYS_NODISCARD inline const Property &PropertyAt(uint32 index) const noexcept KRYS_LIFETIME_BOUND;

    KRYS_NODISCARD inline const Property *begin() const noexcept KRYS_LIFETIME_BOUND;

    KRYS_NODISCARD inline const Property *end() const noexcept KRYS_LIFETIME_BOUND;

    /// @brief Longhand @p property's declaration, or null if it isn't declared or is part of a system font.
    KRYS_NODISCARD Maybe<Property> GetProperty(PropertyId property) const noexcept;

    /// @brief @p property's value serialised, a shorthand's from its longhands; empty if it isn't declared.
    /// @see https://drafts.csswg.org/cssom-1/#dom-cssstyledeclaration-getpropertyvalue
    KRYS_NODISCARD CSSOMString GetPropertyValue(PropertyId property) const noexcept;

    /// @brief Longhand @p property's value as an absolute colour, if it's declared and is one.
    KRYS_NODISCARD Maybe<Colour> PropertyAsColor(PropertyId property) const noexcept;

    /// @brief Longhand @p property's value as a keyword, its initial one if set implicitly.
    KRYS_NODISCARD Maybe<ValueId> PropertyAsValueId(PropertyId property) const noexcept;

    /// @brief Whether @p property is declared `!important`; a shorthand is when all its longhands are.
    KRYS_NODISCARD bool PropertyIsImportant(PropertyId property) const noexcept;

    /// @brief Custom property @p propertyName's declaration, or null if it isn't declared.
    KRYS_NODISCARD Maybe<Property> GetCustomProperty(CSSOMStringView propertyName) const noexcept;

    /// @brief Custom property @p propertyName's value serialised; empty if it isn't declared.
    KRYS_NODISCARD CSSOMString GetCustomPropertyValue(CSSOMStringView propertyName) const noexcept;

    KRYS_NODISCARD bool CustomPropertyIsImportant(CSSOMStringView propertyName) const noexcept;

    /// @brief The mode the block was parsed in.
    KRYS_NODISCARD css::ParserMode ParserMode() const noexcept
    {
      return static_cast<css::ParserMode>(_parserMode);
    }

    KRYS_NODISCARD Ref<MutableStyleProperties> MutableCopy() const noexcept;

    /// @brief This block if it's immutable, or a shared immutable copy of it.
    KRYS_NODISCARD Ref<ImmutableStyleProperties> ImmutableCopyIfNeeded() const noexcept;

    /// @brief A mutable block with @p properties' declarations, those that are declared.
    KRYS_NODISCARD Ref<MutableStyleProperties>
      CopyProperties(Span<const PropertyId> properties) const noexcept;

    /// @brief The block serialised, with longhands collapsed into their shorthands where they can be.
    /// @see https://drafts.csswg.org/cssom-1/#serialize-a-css-declaration-block
    KRYS_NODISCARD CSSOMString AsText(const SerialisationContext &context) const noexcept;

    KRYS_NODISCARD CSSOMStringAtom AsTextAtom(const SerialisationContext &context) const noexcept;

    KRYS_NODISCARD bool IsMutable() const noexcept
    {
      return _isMutable;
    }

    /// @brief Calls @p handler with each resource the values load until it returns true.
    /// @return Whether @p handler returned true.
    KRYS_NODISCARD bool
      TraverseSubresources(KRYS_NOESCAPE const Func<bool(const CachedResource &)> &handler) const noexcept;

    /// @brief Whether any value, or one nested in it, has a relative URL.
    KRYS_NODISCARD bool MayDependOnBaseUrl() const noexcept;

    /// @brief A typical immutable block's size, for estimating a style sheet's memory use.
    KRYS_NODISCARD static size_t AverageSizeInBytes() noexcept;

    /// @brief Whether @p property's longhand is declared here with an equal value.
    KRYS_NODISCARD bool HasSameValue(const Property &property) const noexcept;

    KRYS_NODISCARD inline Maybe<uint32> FindPropertyIndex(PropertyId property) const noexcept;

    KRYS_NODISCARD inline Maybe<uint32> FindCustomPropertyIndex(CSSOMStringView propertyName) const noexcept;
  };
}
