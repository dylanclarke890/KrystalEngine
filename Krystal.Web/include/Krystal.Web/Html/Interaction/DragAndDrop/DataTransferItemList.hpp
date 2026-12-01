/*
 * Copyright (C) 2011 Google Inc. All rights reserved.
 * Copyright (C) 2017 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *     * Redistributions of source code must retain the above copyright
 * notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above
 * copyright notice, this list of conditions and the following disclaimer
 * in the documentation and/or other materials provided with the
 * distribution.
 *     * Neither the name of Google Inc. nor the names of its
 * contributors may be used to endorse or promote products derived from
 * this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "Krystal.Core/Assert.hpp"
#include "Krystal.Core/Attributes.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Macros.hpp"
#include "Krystal.Core/Memory/CanMakeWeakPtr.hpp"
#include "Krystal.Core/Memory/RefPtr.hpp"
#include "Krystal.Core/Memory/WeakPtr.hpp"
#include "Krystal.Core/Types/Maybe.hpp"
#include "Krystal.Web/Dom/Types/DOMString.hpp"
#include "Krystal.Web/Dom/Types/ExceptionOr.hpp"

namespace krys::web
{
  class Document;
  class File;

  class DataTransfer;
  class DataTransferItem;

  /// @brief A data transfer's items, made from its types and files when first asked for.
  /// @note The data transfer owns its item list.
  /// @see https://html.spec.whatwg.org/multipage/dnd.html#the-datatransferitemlist-interface
  class DataTransferItemList final : public CanMakeWeakPtr<DataTransferItemList>
  {
    KRYS_NON_COPY_MOVABLE(DataTransferItemList);

  private:
    WeakPtr<Document> _document;
    DataTransfer &_dataTransfer;
    mutable Maybe<List<Ref<DataTransferItem>>> _items;

  public:
    DataTransferItemList(Document &document, DataTransfer &dataTransfer) noexcept;

    ~DataTransferItemList() noexcept;

#pragma region DataTransferItemList - https://html.spec.whatwg.org/multipage/dnd.html#datatransferitemlist

    /// @see https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-length
    KRYS_NODISCARD uint32 Length() const noexcept;

    KRYS_NODISCARD RefPtr<DataTransferItem> Item(uint32 index) noexcept;

    /// @brief Adds the string @p data of @p type.
    /// @return The new item, null if the data transfer can't be written; `NotSupportedError` if it has a
    /// string of that type.
    /// @see https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-add
    KRYS_NODISCARD ExceptionOr<RefPtr<DataTransferItem>> Add(Document &document, DOMStringView data,
                                                             DOMStringView type) noexcept;

    /// @brief Adds @p file.
    /// @return The new item, or null if the data transfer can't be written.
    /// @see https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-add
    RefPtr<DataTransferItem> Add(Ref<File> &&file) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-remove
    ExceptionOr<void> Remove(uint32 index) noexcept;

    /// @see https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-clear
    void Clear() noexcept;

#pragma endregion

    // DataTransfer owns DataTransferItemList, and DataTransfer is kept alive as long as DataTransferItemList
    // is alive.
    void AddRef() const noexcept;

    void SubRef() const noexcept;

    KRYS_NODISCARD uint32 GetRefCount() const noexcept;

    KRYS_NODISCARD DataTransfer &GetDataTransfer() const noexcept
    {
      return _dataTransfer;
    }

    KRYS_NODISCARD bool IsSupportedPropertyIndex(uint32 index) noexcept;

    /// @brief Removes the string item of @p type, or all the string items if none.
    void DidClearStringData(const Maybe<DOMString> &type) noexcept;

    void DidSetStringData(DOMStringView type) noexcept;

    KRYS_NODISCARD bool HasItems() const noexcept
    {
      return _items.has_value();
    }

    KRYS_NODISCARD const List<Ref<DataTransferItem>> &Items() const noexcept
    {
      krys_debug_assert(_items);
      return *_items;
    }

  private:
    List<Ref<DataTransferItem>> &EnsureItems() const noexcept;
  };
}
