#include "Krystal.Web/SVG/SVGTransform.hpp"

namespace krys::web
{
  ExceptionOr<void> SVGTransform::SetMatrix(DOMMatrix2DInit matrix) noexcept
  {
    // 1. If the SVGTransform object is read only, then throw a NoModificationAllowedError.
    if (IsReadOnly())
    {
      return Exception {ExceptionCode::NoModificationAllowedError};
    }
    // 2. Let newMatrix be the result of DOMMatrixReadOnly.fromMatrix(matrix), including the validate and
    //    fix-up steps for missing values.
    // FIXME: Validate and fix up the dictionary (m11 and a agreeing, and so on) as DOMMatrix does.
    AffineTransform newMatrix {matrix.A.value_or(1), matrix.B.value_or(0), matrix.C.value_or(0),
                               matrix.D.value_or(1), matrix.E.value_or(0), matrix.F.value_or(0)};
    // 3. If newMatrix.is2D() would return true, then set the SVGTransform object's value to a matrix(…) value
    //    that represents the same matrix as newMatrix.
    // 4. Otherwise, set the SVGTransform object's value to a matrix3d(…) value that represents the same
    //    matrix as newMatrix. (Skipped: a DOMMatrix2DInit is always 2D.)
    _value.SetMatrix(newMatrix);
    // 5. In either case, matrix object gets synchronized to the SVGTransform object's value.
    // 6. If the SVGTransform object reflects a presentation attribute value of an element, then reserialize
    //    the reflected attribute.
    CommitChange();
    return {};
  }
}
