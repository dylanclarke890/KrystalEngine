#pragma once

#include "Krystal.Booey.Tests/FragmentPainting.hpp"
#include "Krystal.Core/Containers/List.hpp"
#include "Krystal.Core/Types/Func.hpp"
#include "Krystal.Web/DOM/Nodes/Document.hpp"
#include "Krystal.Web/HTML/Elements/HTMLInputElement.hpp"

#include <initializer_list>
#include <string>

namespace krys::boo::tests
{
  /// @brief Paints @p html with the fragment tree and with the render tree, once the elements with the ids
  /// in @p scrolls are scrolled to their positions and @p setup has run on the document.
  KRYS_NODISCARD Pair<GoldenImage, GoldenImage>
    PaintFragmentsAndRenderTree(utf8_string html, const List<Pair<utf8_string, PointI>> &scrolls = {},
                                const Func<void(web::Document &)> &setup = {});

  /// @brief Paints @p html with the render tree and with the fragment tree, and checks they match, once the
  /// elements with the ids in @p scrolls are scrolled to their positions and @p setup has run on the
  /// document.
  void CheckFragmentPaintingMatchesRenderTree(const std::string &name, utf8_string html,
                                              const List<Pair<utf8_string, PointI>> &scrolls = {},
                                              const Func<void(web::Document &)> &setup = {},
                                              uint32 tolerance = 2u);

  /// @brief Adds the font whose `X` fills its em square, from 0.8em above the baseline, and whose `p` is
  /// what of that's below it.
  KRYS_NODISCARD bool AddSquareFont();

  /// @brief What the SVG images in scenes show, 100x50, and more that's above it.
  constexpr inline utf8_stringview SceneShapes = u8"<path d='M0 0h100v50H0z' fill='#cde'/>"
                                                 u8"<circle cx='50' cy='25' r='22' fill='#c35'/>"
                                                 u8"<path d='M0 0l100 50' stroke='#238' stroke-width='3'/>";

  constexpr inline utf8_stringview SceneShapesAbove = u8"<circle cx='50' cy='-12' r='8' fill='#3a6'/>";

  /// @brief What @p name, between two `@`s in a scene, stands for there, if anything: `picture`, a 40x20
  /// image in four colours; `dots`, a 4x4 one; `shapes` or `shapes and above`, what SVG images show; `svg
  /// <attributes>` or `svg and above <attributes>`, one with those on its root, and with a view `v`.
  KRYS_NODISCARD Maybe<utf8_string> ScenePicture(utf8_stringview name);

  /// @brief @p scene with what ScenePicture() says of the names in it.
  KRYS_NODISCARD utf8_string WithScenePictures(utf8_stringview scene);

  /// @brief Paints @p body, in a page with 8px margins and 16px text on 20px lines, with both engines.
  KRYS_NODISCARD Pair<GoldenImage, GoldenImage> PaintSceneWithBoth(utf8_stringview body);

  /// @brief Checks that @p actual, scene @p index of those called @p name, is @p expected.
  void CheckSceneIs(const std::string &name, size_t index, const GoldenImage &actual,
                    const GoldenImage &expected, uint32 tolerance = 2u);

  /// @brief Checks that both engines paint each of @p bodies alike.
  void CheckScenesMatchRenderTree(const std::string &name, std::initializer_list<utf8_stringview> bodies);

  /// @brief Checks that the new pipeline paints the first of each of @p pairs, which the render tree paints
  /// wrong, as the render tree paints the second.
  /// @param tolerance How different their colours can be.
  void CheckScenesPaintLike(const std::string &name,
                            std::initializer_list<Pair<utf8_stringview, utf8_stringview>> pairs,
                            uint32 tolerance = 2u);

  /// @brief Checks that the new pipeline paints the first of each of @p pairs as it does the second.
  void CheckScenesPaintAlike(const std::string &name,
                             std::initializer_list<Pair<utf8_stringview, utf8_stringview>> pairs);

  /// @brief Selects from @p startOffset into the first child of the element with id @p startId to
  /// @p endOffset into that of @p endId.
  void SelectForFragmentPainting(web::Document &document, const char8_t *startId, uint32 startOffset,
                                 const char8_t *endId, uint32 endOffset, bool inElements = false);

  /// @brief The same image as it is without that turn.
  constexpr inline utf8_stringview TurnedImageAsStored =
    u8"data:image/jpeg;base64,/9j/2wBDAAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEBAQEB"
    u8"AQEBAQEBAQEBAQEBAQEBAQEBAQEBAT/wAARCAAQACADAREAAhEAAxEA/8QAHwAAAAAMAAAAAAAAAAAAAAAAAAECA"
    u8"wQFBgcICQoL/8QAFBABAAAAAAAAAAAAAAAAAAAAAP/aAAwDAQACAAMAAD8Adad+i+NOS0sU7BGWeOdChpNqm2oSD"
    u8"xD30W53aRmACIY79F8//9k=";

  /// @brief @p markup with each `$` in it replaced by @p image's URL.
  KRYS_NODISCARD utf8_string WithImage(utf8_stringview markup, utf8_stringview image);
}
