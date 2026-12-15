#pragma once

#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Concepts.hpp"
#include "Krystal.Core/Memory/RefCounted.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Move.hpp"
#include "Krystal.Core/TypeTraits.hpp"
#include <cstddef>
#include <new>

namespace krys::web::css
{
  /// @brief How a declaration stores a value of its property's specified type in its payload: the value
  /// itself if it fits, or a reference to a box that the declaration's copies share.
  struct PropertyValueStorage
  {
    /// @brief The size and alignment of a payload: a number and its unit, or a pointer and a tag.
    constexpr static size_t PayloadSize = 16uz;
    constexpr static size_t PayloadAlignment = 8uz;

    /// @brief Whether a @p T is held in place. One that can't be copied is boxed whatever its size.
    template <typename T>
    constexpr static bool IsInline =
      sizeof(T) <= PayloadSize && alignof(T) <= PayloadAlignment && CopyConstructible<T>;

    template <typename T>
    struct Box final : RefCounted<Box<T>>
    {
      const T Value;

      explicit Box(T &&value) noexcept : Value(krys::move(value))
      {
      }
    };

    /// @brief The object in the payload of a declaration of a @p T.
    template <typename T>
    using Stored = conditional_t<IsInline<T>, T, Ref<const Box<T>>>;

    /// @brief Stores @p value in @p payload, which holds nothing.
    template <typename T>
    static void Construct(std::byte *payload, T value) noexcept
    {
      static_assert(sizeof(Stored<T>) <= PayloadSize && alignof(Stored<T>) <= PayloadAlignment);
      if constexpr (IsInline<T>)
      {
        new (static_cast<void *>(payload)) T(krys::move(value));
      }
      else
      {
        new (static_cast<void *>(payload)) Stored<T>(AdoptRef(*new Box<T>(krys::move(value))));
      }
    }

    template <typename T>
    KRYS_NODISCARD static Stored<T> &StoredIn(std::byte *payload) noexcept
    {
      return *std::launder(reinterpret_cast<Stored<T> *>(payload));
    }

    template <typename T>
    KRYS_NODISCARD static const Stored<T> &StoredIn(const std::byte *payload) noexcept
    {
      return *std::launder(reinterpret_cast<const Stored<T> *>(payload));
    }

    template <typename T>
    KRYS_NODISCARD static const T &Get(const std::byte *payload) noexcept
    {
      if constexpr (IsInline<T>)
      {
        return StoredIn<T>(payload);
      }
      else
      {
        return StoredIn<T>(payload)->Value;
      }
    }
  };
}
