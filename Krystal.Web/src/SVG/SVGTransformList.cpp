#include "Krystal.Web/SVG/SVGTransformList.hpp"
#include "Krystal.Core/Strings/StringBuilder.hpp"

namespace krys::web
{
  ExceptionOr<Ref<SVGTransform>>
    SVGTransformList::CreateSVGTransformFromMatrix(DOMMatrix2DInit &&matrixInit) noexcept
  {
    // 1. Let transform be a newly created SVGTransform object that is detached.
    Ref transform = SVGTransform::Create();

    // 2. Follow the steps that would be run if the setMatrix method on transform were called, passing matrix
    //    as its argument.
    auto result = transform->SetMatrix(krys::move(matrixInit));
    if (result.HasException())
    {
      return result.ReleaseException();
    }

    // 3. Return transform.
    return transform;
  }

  ExceptionOr<RefPtr<SVGTransform>> SVGTransformList::Consolidate() noexcept
  {
    // 1. If the SVGTransformList object is read only, then throw a NoModificationAllowedError.
    auto canAlter = CanAlterList();
    if (canAlter.HasException())
    {
      return canAlter.ReleaseException();
    }

    // 2. If the list is empty, return null.
    if (_items.empty())
    {
      return RefPtr<SVGTransform> {};
    }

    // 5. Let matrix be the matrix value obtained by beginning with an identity matrix, and then
    //    post-multiplying the value of the matrix object for each SVGTransform in the list, in order.
    auto matrix = Concatenate();

    // 3. Detach and then remove all elements in the list.
    ClearItems();

    // 4. Let transform be a newly created SVGTransform object.
    // 6. Set the components of transform's matrix object to the component values in matrix.
    // 7. If transform's matrix object would return true from its is2d method, then set transform's value to a
    //    matrix(…) value that represents the same matrix as the matrix object. Otherwise, set transform's
    //    value to a matrix3d(…) value that represents the same matrix as the matrix object. (The matrix is
    //    always 2D.)
    auto transform = SVGTransform::Create(matrix);

    RefPtr<SVGTransform> item = Append(krys::move(transform));
    CommitChange();
    return item;
  }

  AffineTransform SVGTransformList::Concatenate() const noexcept
  {
    AffineTransform result;
    for (const auto &transform : _items)
    {
      result *= transform->Matrix().Value();
    }
    return result;
  }

  void SVGTransformList::Parse(DOMStringView value) noexcept
  {
    auto transforms = svg::ParseTransformList(value);
    if (!transforms)
    {
      ClearItems();
      return;
    }

    // Keep the items up to the first whose function changed, so references to them stay live.
    size_t kept = 0;
    while (kept < transforms->size() && kept < _items.size()
           && _items[kept]->Value().Type() == (*transforms)[kept].Type())
    {
      _items[kept]->Value().SetFrom((*transforms)[kept]);
      ++kept;
    }
    Resize(kept);
    for (size_t i = kept; i < transforms->size(); ++i)
    {
      Append(SVGTransform::Create(krys::move((*transforms)[i])));
    }
  }

  DOMString SVGTransformList::ValueAsString() const noexcept
  {
    StringBuilder builder;
    for (const auto &transform : _items)
    {
      if (builder.Length())
      {
        builder.Append(u8' ');
      }
      builder.Append(transform->Value().ToString());
    }
    return krys::move(builder).ToString();
  }
}
