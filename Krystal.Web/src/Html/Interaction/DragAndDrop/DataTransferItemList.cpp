/*
 * Copyright (C) 2017-2022 Apple Inc. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
 * OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "Krystal.Web/Html/Interaction/DragAndDrop/DataTransferItemList.hpp"
#include "Krystal.Core/Strings/ASCII.hpp"
#include "Krystal.Web/Dom/Nodes/Document.hpp"
#include "Krystal.Web/FileApi/FileList.hpp"
#include "Krystal.Web/Html/Interaction/DragAndDrop/DataTransfer.hpp"
#include "Krystal.Web/Html/Interaction/DragAndDrop/DataTransferItem.hpp"
#include "Krystal.Web/Platform/Pasteboard/Pasteboard.hpp"
#include <algorithm>

namespace krys::web
{
  namespace
  {
    void RemoveStringItemOfLowercasedType(List<Ref<DataTransferItem>> &items,
                                          DOMStringView lowercasedType) noexcept
    {
      auto it = std::ranges::find_if(items, [&](auto &item)
                                     { return !item->IsFile() && item->Type() == lowercasedType; });
      if (it == items.end())
      {
        return;
      }
      (*it)->ClearListAndPutIntoDisabledMode();
      items.erase(it);
    }
  }

  DataTransferItemList::DataTransferItemList(Document &document, DataTransfer &dataTransfer) noexcept
      : _document(CreateWeakPtr(&document)), _dataTransfer(dataTransfer)
  {
  }

  DataTransferItemList::~DataTransferItemList() noexcept = default;

#pragma region DataTransferItemList

  uint32 DataTransferItemList::Length() const noexcept
  {
    return static_cast<uint32>(EnsureItems().size());
  }

  RefPtr<DataTransferItem> DataTransferItemList::Item(uint32 index) noexcept
  {
    auto &items = EnsureItems();
    if (items.size() <= index)
    {
      return nullptr;
    }
    return items[index];
  }

  // https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-add
  ExceptionOr<RefPtr<DataTransferItem>> DataTransferItemList::Add(Document &document, DOMStringView data,
                                                                  DOMStringView type) noexcept
  {
    // 1. If the DataTransferItemList object is not in the read/write mode, return null.
    if (!_dataTransfer.CanWriteData())
    {
      return RefPtr<DataTransferItem>();
    }

    // 2. If the first argument to the method is a string: If there is already an item in the drag data store
    //    item list whose kind is text and whose type string is equal to the value of the method's second
    //    argument, converted to ASCII lowercase, then throw a "NotSupportedError" DOMException. Otherwise,
    //    add an item to the drag data store item list whose kind is text, whose type string is equal to the
    //    value of the method's second argument, converted to ASCII lowercase, and whose data is the string
    //    given by the method's first argument.
    // 3. Determine the value of the indexed property corresponding to the newly added item, and return that
    //    value (a newly created DataTransferItem object).
    for (auto &item : EnsureItems())
    {
      if (!item->IsFile() && text::IsASCIICaselessEqual(item->Type(), type))
      {
        return Exception {ExceptionCode::NotSupportedError};
      }
    }

    DOMString lowercasedType = text::ToASCIILower(type);

    _dataTransfer.SetDataFromItemList(document, lowercasedType, data);
    krys_debug_assert(_items);
    _items->push_back(
      DataTransferItem::Create(CreateWeakPtr(this), lowercasedType, DataTransferItem::Kind::String));
    return RefPtr<DataTransferItem>(_items->back());
  }

  // https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-add
  RefPtr<DataTransferItem> DataTransferItemList::Add(Ref<File> &&file) noexcept
  {
    // 1. If the DataTransferItemList object is not in the read/write mode, return null.
    // 2. If the first argument to the method is a File: Add an item to the drag data store item list whose
    //    kind is File, whose type string is the type of the File, converted to ASCII lowercase, and whose
    //    data is the same as the File's data.
    // (A File's type is already lowercase.)
    // 3. Determine the value of the indexed property corresponding to the newly added item, and return that
    //    value (a newly created DataTransferItem object).
    if (!_dataTransfer.CanWriteData())
    {
      return nullptr;
    }

    auto type = DOMString(file->Type());
    EnsureItems().push_back(DataTransferItem::Create(CreateWeakPtr(this), type, krys::move(file)));
    _dataTransfer.DidAddFileToItemList();
    return _items->back();
  }

  // https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-remove
  ExceptionOr<void> DataTransferItemList::Remove(uint32 index) noexcept
  {
    // 1. If the DataTransferItemList object is not in the read/write mode, throw an "InvalidStateError"
    //    DOMException.
    if (!_dataTransfer.CanWriteData())
    {
      return Exception {ExceptionCode::InvalidStateError};
    }

    // 2. If the drag data store does not contain an indexth item, then return.
    auto &items = EnsureItems();
    if (items.size() <= index)
    {
      return {};
    }

    // 3. Remove the indexth item from the drag data store.

    // FIXME: Remove the file from the pasteboard object once we add support for it.
    Ref<DataTransferItem> removedItem = items[index];
    if (!removedItem->IsFile())
    {
      _dataTransfer.GetPasteboard().Clear(removedItem->Type());
    }
    removedItem->ClearListAndPutIntoDisabledMode();
    items.erase(items.begin() + index);
    if (removedItem->IsFile())
    {
      _dataTransfer.UpdateFileList(_document.get());
    }

    return {};
  }

  // https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransferitemlist-clear
  void DataTransferItemList::Clear() noexcept
  {
    // The clear() method, if the DataTransferItemList object is in the read/write mode, must remove all the
    // items from the drag data store. Otherwise, it must do nothing.
    if (!_dataTransfer.CanWriteData())
    {
      return;
    }

    _dataTransfer.GetPasteboard().Clear();
    _dataTransfer.DidClearData(null);
    bool removedItemContainingFile = false;
    if (_items)
    {
      for (auto &item : *_items)
      {
        removedItemContainingFile |= item->IsFile();
        item->ClearListAndPutIntoDisabledMode();
      }
      _items->clear();
    }

    if (removedItemContainingFile)
    {
      _dataTransfer.UpdateFileList(_document.get());
    }
  }

#pragma endregion

  void DataTransferItemList::AddRef() const noexcept
  {
    _dataTransfer.AddRef();
  }

  void DataTransferItemList::SubRef() const noexcept
  {
    _dataTransfer.SubRef();
  }

  uint32 DataTransferItemList::GetRefCount() const noexcept
  {
    return _dataTransfer.GetRefCount();
  }

  bool DataTransferItemList::IsSupportedPropertyIndex(uint32 index) noexcept
  {
    return index < EnsureItems().size();
  }

  List<Ref<DataTransferItem>> &DataTransferItemList::EnsureItems() const noexcept
  {
    _dataTransfer.CheckClipboardEntry();
    if (_items)
    {
      return *_items;
    }

    auto *self = const_cast<DataTransferItemList *>(this);
    List<Ref<DataTransferItem>> items;
    if (RefPtr<Document> document = ShareRefPtr(_document.get()))
    {
      for (auto &type : _dataTransfer.TypesForItemList(*document))
      {
        items.push_back(DataTransferItem::Create(CreateWeakPtr(self), text::ToASCIILower(type),
                                                 DataTransferItem::Kind::String));
      }

      if (_dataTransfer.CanReadData())
      {
        for (auto &file : _dataTransfer.Files(*document).Files())
        {
          items.push_back(DataTransferItem::Create(CreateWeakPtr(self), file->Type(), Ref<File>(file)));
        }
      }
    }

    _items = krys::move(items);

    return *_items;
  }

  void DataTransferItemList::DidClearStringData(const Maybe<DOMString> &type) noexcept
  {
    if (!_items)
    {
      return;
    }

    auto &items = *_items;
    if (type)
    {
      return RemoveStringItemOfLowercasedType(items, text::ToASCIILower(*type));
    }

    for (auto &item : items)
    {
      if (!item->IsFile())
      {
        item->ClearListAndPutIntoDisabledMode();
      }
    }
    std::erase_if(items, [](auto &item) { return !item->IsFile(); });
  }

  // https://html.spec.whatwg.org/multipage/dnd.html#dom-datatransfer-setdata
  void DataTransferItemList::DidSetStringData(DOMStringView type) noexcept
  {
    if (!_items)
    {
      return;
    }

    DOMString lowercasedType = text::ToASCIILower(type);
    RemoveStringItemOfLowercasedType(*_items, lowercasedType);

    _items->push_back(
      DataTransferItem::Create(CreateWeakPtr(this), lowercasedType, DataTransferItem::Kind::String));
  }
}
