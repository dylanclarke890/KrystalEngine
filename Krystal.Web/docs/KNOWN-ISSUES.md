# Known issues

Known bugs and missing features in Krystal.Web, by area. A bug with a `[!shouldfail]` test names it; most entries also have a `// FIXME:` where the fix goes. Remove an entry when it's fixed, and add one for a bug that's found but not fixed, with a `[!shouldfail]` test when one can be written.

What's out of scope by choice (scripting, the network, frames, workers and the rest), and what's planned for later (video, accessibility and the rest), is in `OVERVIEW.md` and isn't repeated here. Where Krystal.Web deliberately differs from a specification or Chrome, it's in `DIFFERENCES.md`. Issues in Render2D and Krystal.Booey are in `Krystal.Gfx/docs/OVERVIEW.md` and `Krystal.Booey/docs/OVERVIEW.md`.

## Threads

### Missing

- Krystal.Web runs on one thread, and it has to be the program's main thread. Its process-wide state has no locks: the singletons and caches (`MemoryCache`, `FontCache`, `FontDatabase`, `RenderTheme`, `PlatformStrategies`, the style sheet, selector query and text breaking caches, and the other `Singleton()`s and `NeverDestroyed` statics), the event loop (`html::EventLoop::Current()`), the mutation observer state (`MutationObserverAlgorithms`) and the backup element queue of custom element reactions (`CustomElementReactionQueue.cpp`). The state kept in `MainThreadNeverDestroyed` (the CSS value pool, the font cache and database, the event loop, settings and others) and `ImageFrameWorkQueue` assert `IsMainThread()`, and Krystal.Booey's compositor reads the event loop's time directly. Running Krystal.Web on a thread of its own needs those checks to mean Krystal.Web's thread, with Krystal.Booey's view moving with it and the host posting `Run(now)` to it; running pages on several threads needs that state per agent, or locked where it's shared (the memory and font caches).
- Krystal.Core's string atoms and timers are per thread: atoms for the same string made on different threads aren't equal and mustn't be copied or released on another thread, and a timer is driven by, and must be stopped on, the thread that started it. Work handed to another thread (image decoding, file reads) mustn't make atoms or start timers.
- DOM, style and render objects are `RefCounted`, whose counts aren't atomic or checked for their thread. Only `DisplayList`, `Path`'s shared Krystal.Paint path, `Gradient` and `Color`'s out-of-line components are `ThreadSafeRefCounted`.
- Only image decoding leaves the main thread, on the host's work queue. Glyph rasterisation, canvas encoding (`toDataUrl`, `toBlob`) and SVG image rasterisation still run on it.
- Image objects can't be shared between threads. `ImageBuffer`, `ImageSource` (and `BitmapImageSource`), `img::ImageDecoder` and `ImageFrameWorkQueue` are single-threaded `RefCounted` (all but the decoder with `CanMakeWeakPtr`), and their state (frame caches, decoding state, observers) is unlocked. Decoding works by handing a decoder to a work queue job and back (`ImageFrameWorkQueue`), so only one thread holds it at a time. Sharing them (a compositor or decoding thread that keeps references, as WebKit does) needs Krystal.Core's `RefCountedThreadSafeAndCanMakeWeakPtrThreadSafe` and `ThreadSafeWeakPtr` for their references, and locks or thread checks for their state: changing the base class alone only makes the counts atomic.

## DOM

### Bugs


### Missing

- `title` is never shown (nor an SVG `<a>`'s `xlink:title`, which Chrome shows): there's no advisory information, no `HitTestResult::Title`, no tooltip hook on the Krystal.Web client, and Krystal.Booey draws no tooltips.
- No customized built-in elements: definitions have no `extends`, and an element's `is` value is kept (cloned, serialised) but never looks up a definition. Elements created with an `is` value are uncustomized.
- `DocumentTouch` (`createTouch`, `createTouchList`) is not implemented; `Touch` has no constructor and there is no `TouchInit`.
- `DataTransferItem` has no `getAsEntry` (no file system API).

## HTML elements and forms

### Missing

- A number input in a locale with other digits (Arabic-Indic, say) shows its value in them, but digits typed are inserted as ASCII ones; the decimal separator typed is the locale's.
- Customizable `<select>`: `appearance: base-select` on the select alone gives a picker with base appearance, where without `::picker(select)` opting in too it should be the native one, as `RenderMenuList` owns the popup menu. List boxes ignore `appearance: base-select` and stay native. Type-ahead with the picker open changes the selection, where it should move the focus. Page Up and Page Down move ten options, not a viewport's worth. A `legend` in an `optgroup` isn't its label in a native menu.
- `<img>` lacks the `Image()` constructor (FIXME in `HTMLImageElement.hpp`), and `sizes=auto` (auto sizes for lazy images: `auto` is an invalid size), and doesn't select a source again when media queries change (FIXME in `HTMLImageElement.cpp`). `HTMLImageLoader` has no `<object>` fallback (FIXME); `ImageLoader`'s reuse of available images has no preloads (FIXME).
- `HTMLLinkElement` recognises only `rel=stylesheet`, `alternate` and `icon`: no `expect` (internal resource links that block rendering until an element is parsed; FIXME in `HTMLLinkElement.cpp`), preloads, manifests, integrity, referrer policies or priorities (no `LinkRelAttribute`/`LinkLoader`).
- `<a ping>` and referrers are not implemented; the `download` attribute is only passed to the host. `<object usemap>` is not supported, and `<object>` and `<embed>` don't display images, so an object always shows its fallback content.

## CSS parsing and CSSOM

### Bugs

- `vertical-align` takes the user agent sheet's non-standard `-internal-baseline-middle` there (`VerticalAlign`).
- `image-rendering` takes the legacy `optimizeSpeed` and `optimizeQuality` and lacks css-images-3's `smooth` and `high-quality` (`ImageRendering`).
- `grid-auto-flow` takes a non-standard `normal`, its initial value rather than css-grid-2's `row`, which grid lanes resolve from `grid-template-*` (`GridAutoFlow`); css-grid-3 hasn't settled the property for their direction.
- `@counter-style`'s `system` takes the user agent sheet's non-standard `-internal-*` systems there (disclosure triangles, Chinese and Ethiopic numbering; `CounterStyleSystemDescriptor`), which standard systems or predefined styles should replace.
- `text-align` takes the user agent sheet's non-standard `-internal-left`, `-internal-right`, `-internal-center` and `-internal-th-center` there (`TextAlign`), for the `align` attribute and `<th>`.
- The non-standard `-internal-text-security` property (`TextSecurity`) draws password fields' text as discs, which a standard mechanism should replace.
- Sheets outside the preferred style sheet set don't apply, but their `disabled` reads false: CSSOM sets their disabled flag when they're added and when another set is enabled (`TreeScopeStyleSheets` decides at collection instead; FIXME).
- `-webkit-focus-ring-color` is still a color in the user agent sheet and in quirks mode (`ColorParsing.cpp`), though non-standard features are dropped: the sheet needs a standard colour for focus rings before it can go.

### Missing

- No user or extension style sheets: `TreeScopeRuleSets` has no user origin and `css::TreeScopeStyle` has no injected author sheets (FIXME), and user style sheets' `@import`s and load options aren't handled.

## Style (cascade and computed values)

### Bugs

- A shadow tree's `@counter-style` rules can't `extends` or fall back to the document's author counter styles, and counter style names are looked up from the element's tree rather than from the tree of the style sheet that named them (`ResolvedCounterStyleFor` in `TreeScopedCounterStyles.cpp`; FIXME and test in `tests/Rendering/GeneratedContent/RenderListMarker.cpp`).

### Missing

- `css::LoadPendingResources` has no user agent shadow tree support and no anonymous mode for masks (FIXME).

## Animations

### Missing

- Scroll and view timelines have no accelerated representation (no threaded animations), and a change in view timeline metrics doesn't update the timeline (FIXME in `KeyframeEffect.cpp`).
- Image animations pause out of view and resume (`RenderView::AddRendererWithPausedImageAnimations`), and there is no per-element animation control (`RenderElement::AllowsAnimation` follows only the page's `SetImageAnimationEnabled`; FIXME).

## Layout

### Bugs

- A transformed box doesn't add its transformed rect to its container's scrollable overflow (FIXME in `RenderBox::LayoutOverflowRectForPropagation`). Porting upstream's transform makes the overflow stretch balanced columns, which Chrome doesn't: the last column set grows to the flow's layout overflow, so `RenderMultiColumnSet::CalculateBalancedHeight` sees more columns than specified and stretches them (the `multicol` golden's rotated box). Fixing it needs balancing to ignore overflow from transforms.
- `Grid::GridItemSpanIgnoringCollapsedTracks` builds its span with the span's length as its end line, so `margin-trim: inline-start` on a grid whose item follows collapsed `auto-fit` tracks fails `GridSpan`'s assertion in `RenderGrid::IsChildEligibleForMarginTrim`. The new pipeline handles it (`BlockLayout: grid margin trimming after collapsed tracks`).
- `RenderGrid::GridAreaRangeForOutOfFlow` gives logical column ranges that positioned layout places from the left (or the top), so a right-to-left grid's absolutely positioned children's areas aren't mirrored, nor are a `sideways-lr` grid's, whose inline axis runs up. The new pipeline mirrors them (`BlockLayout: absolutely positioned children of right-to-left grids`, `BlockLayout: absolutely positioned children of sideways-lr grids`).
- `RenderGrid::LayoutMasonry` computes the columns' content alignment before placing the items along masonry columns, from the space the columns' gaps leave, so `justify-content` aligns them as if they took none. The new pipeline aligns them by what they take (`BlockLayout: content alignment along masonry columns`).
- `RenderGrid::ComputeAutoRepeatTracksCount` takes the min size `aspect-ratio` carries over from the other axis as a content size though it's of the border box, and for rows carries the min height over to a width rather than the min width to a height. The new pipeline carries the min height to a content width for `auto-fill` columns; its rows repeat in the height the ratio gives the grid.
- `RenderTable` takes a stretched or flexed height as its border box less only its bottom border and padding, so a stretched table is its top border and padding too tall. The new pipeline subtracts both.
- In `vertical-rl`, the render tree places an absolutely positioned box whose containing block is a relatively positioned inline box from the inline box's unflipped position, so it ends up off the inline box's padding box (by its padding, or further with more lines before it). The new pipeline places it in the padding box (`BlockLayout: positioned inline containing blocks in vertical-rl`).
- `RenderBlock::ComputeChildPreferredLogicalWidths` takes an orthogonal child that hasn't been laid out as wide as its `ComputeLogicalHeightWithoutLayout`, its borders and padding alone, so a shrink-to-fit container around it is too narrow for its content. The new pipeline lays it out to find its height (`BlockLayout: shrink-to-fit containers around orthogonal boxes`, `BlockLayout: a sideways line fits a button's borders and padding`).
- `RenderBox::ComputeLogicalHeight` shares an orthogonal box's auto inline margins across its containing block's whole content width, not the line beside the floats it avoids, and the box is then moved past the floats, so it sits off centre. The new pipeline centres it beside them, as it does a box in its parent's writing mode (`BlockLayout: auto margins of orthogonal float avoiders`).
- In the collapsing border model, `RenderTableCell::BorderStart`, `BorderEnd`, `BorderBefore` and `BorderAfter`, which a cell's own logical sizes read, give the halves of the collapsed borders on the table's start, end, before and after sides, so an orthogonal cell pairs them up along the wrong axes: its column is sized for its top and bottom halves and its row for its left and right ones, and `vertical-align` pads it out to them. The new pipeline takes them on the cell's physical sides (`BlockLayout: collapsed borders of orthogonal table cells`).
- `LineClampUpdater` puts a block container's `line-clamp` back to what it was before it once its content is laid out, less only its own lines, so the lines of the blocks inside a block with block children don't count: under `line-clamp: 3`, a paragraph of one line in a `section` leaves three lines for the paragraph after the `section`. The new pipeline counts them (`BlockLayout: line clamps count the lines of nested blocks`).
- `TextBoxTrimmer`, laying a block container out again to trim the end of its last formatted line when that line is in a block inside it, trims its first formatted line only if it's in that same block, so a block that ends the last line of a block container's inline content leaves that container's first line untrimmed. The new pipeline keeps trimming it (`BlockLayout: text box trimming keeps the first line trimmed when a block ends the last`).
- `LineLayout::EnclosingBorderBoxRectFor` transposes an inline box's logical rect in vertical writing modes without flipping its inline axis for `sideways-lr`, whose lines run up, so an inline box's bounding box runs down from the top while its text runs up from the bottom; nor does it mirror its line-relative block offset in `vertical-lr`, whose lines' over side is their block end, so there the box is on the wrong side of its line (across a ruby annotation, or a pixel off its text). The display boxes painted are right. The new pipeline places inline boxes with their text (`BlockLayout: inline boxes in sideways-lr`, `BlockLayout: an inline box in vertical-lr is where its text is in its line`).
- `RenderGrid::LayoutGrid`, sizing a size-contained grid's rows again once its height is known, sizes them in that height with its border, padding and scrollbar added, so its rows stretch past its content box by them. The new pipeline sizes them in its content height (`BlockLayout: a size-contained grid sizes its rows in its content height`).
- `RenderTextControl::ComputeLogicalHeight`, with `field-sizing: content`, makes a control with a placeholder higher than its text only as high as the placeholder's border box, leaving its own borders and padding out, so a `textarea`'s placeholder overflows it and gives it a scrollbar. The new pipeline fits the placeholder inside them (`BlockLayout: a field sized by its content fits its placeholder inside its padding`).
- `RenderTextControlSingleLine::Layout` doesn't clear a text field's layout overflow as `RenderBlock::Layout` does for the other controls that clip their content, and only lines leave it out, so a scroll container around a block-level field lower than its text scrolls to where the text was before it was centred. The new pipeline adds none (`BlockLayout: a block-level text field's text adds no scrollable overflow`).
- A checkbox or radio button with `appearance: none` and content (from `::before`, say) sits on the line by its bottom margin edge: `BaselineForBox` (`LayoutIntegrationBoxGeometryUpdater.cpp`) returns no baseline for a form control whose first child isn't a box. The new pipeline gives it its text's, as any inline-block's (`BlockLayout: a checkbox without an appearance sits on its text's baseline`).
- `RenderTreeBuilder::Ruby::FindOrCreateParentForStyleBasedRubyChild` puts what comes after a ruby inside a block-level ruby container (a floated or absolutely positioned `ruby`) into the anonymous ruby container at its start, so it's shown before that ruby, out of order. The new pipeline starts another anonymous ruby container after it (`BlockLayout: a block-level ruby container keeps its content in order`).
- `RenderBox::TopLeftLocationWithFlipping` flips a table row's or cell's location, which is from its section, against its containing block, the table, so where the table's block axis is flipped (`vertical-rl`), mapping them and what's in them to the view (`LocalToAbsolute`, and so their client rects) is off by what's between the table's border box and the section, such as a caption or the table's collapsed border. They're painted in the right place. The new pipeline's tests correct for it (`BlockLayoutTableFlipError`).
- `RenderFlexibleBox::ComputeMainAxisExtentForFlexItem` adds a column item's scrollbar to its content height, which is 0 when the scrollbar doesn't fit, so the item is at least as high as its scrollbar (a row's item isn't as wide); and a box in `vertical-rl` narrower than its scrollbar starts its content outside its border box, by what the scrollbar doesn't fit by. The new pipeline keeps both inside the sizes they're given (`BlockLayout: scrollbars don't grow the boxes they don't fit in`).
- `BaselineForBox` (`LayoutIntegrationBoxGeometryUpdater.cpp`) stands a slider on its bottom edge in vertical text, whose lines align the centres of their boxes, so the line is wider than it needs to be. The new pipeline centres it (`BlockLayout: a slider is centred on a vertical line`). A `progress` with `overflow: scroll`, whose scrollbars don't fit in the theme's bar, is placed below its line; the new pipeline keeps it on it (`BlockLayout: a progress bar's scrollbars don't move it`).
- `RenderLayerScrollableArea::UpdateScrollbarsAfterLayout` lays a scroll container out again once when its auto scrollbars change, so a scrollbar that only the first change brings (the horizontal one, after the vertical one narrows the box) takes no room from its content. In vertical writing modes that's the inline size: the content keeps the inline size it had without it, and a flex row's items are aligned as if it took no room. The new pipeline lays the box out again until its scrollbars settle (`BlockLayout: content alignment in vertical flex scroll containers`).
- `RenderBlock::BlockSelectionGaps` takes a multi-column container's flow thread, a selection root that fills no gaps, as a block as high as its whole flow in one column, so the gaps after the container are filled from that far down, over the blocks after it. The new pipeline leaves the container whole and fills the gaps around it (`FragmentPainting: a multi-column container's selection gaps stay out of the blocks after it`).
- `RenderMultiColumnSet::FindRunWithTallestColumns` measures a column set's first content run from the flow's start rather than the set's, so in a set after a spanner with forced breaks the first run looks taller than it is, takes the implicit breaks, and balancing settles on columns too high. The new pipeline measures from the set's start (`BlockLayout: a column set after a spanner balances its runs from its own start`).
- `RenderTreeBuilder::MultiColumn`'s `IsValidColumnSpanner` takes a `column-span: all` box inside a block formatting context root in the flow (a `flow-root` or `overflow: hidden` block) for a spanner, though only one in the multi-column container's own block formatting context spans its columns (as in Chrome). The new pipeline's spanners follow the spec (`BlockLayout: a column-span: all box in a block formatting context in the flow doesn't span`).
- `RenderBox::ShrinkToAvoidFloats` checks the physical `width` for auto rather than the inline size, so in a vertical writing mode a block formatting context root with a `width` (its block size) doesn't narrow beside floats and goes past them, while one with a `height` (its inline size) does narrow. The new pipeline narrows by the inline size (`BlockLayout: float avoiders with a block size in vertical writing modes`).
- A fieldset sized by a content-box `aspect-ratio`, or by a percentage height in a table cell, counts what its legend adds to its border twice in the render tree. The new pipeline counts it once (`BlockLayout: what a legend adds to its fieldset's border counts once`).
- A floated `overflow: scroll` fieldset whose legend leaves less room than its scrollbar takes makes the block formatting context around it higher than its margin box in the render tree. The new pipeline contains it at its height (`BlockLayout: a floated fieldset too short for its scrollbar is contained at its height`).
- A line that starts below a float whose bottom is between pixels starts at the whole pixel above it in the render tree, over the end of the float. The new pipeline starts it at the float's exact bottom (`BlockLayout: a line below a float starts at its exact bottom`).
- The render tree sizes formulas in ways the new pipeline doesn't (`MathLayout: where the render tree is wrong`): inline math ignores `min-width` and `max-width`; `width` and `height` on math elements ignore `box-sizing` and percentages; `contain: size` keeps the content's size; several pairs of scripts after a slanted operator make a formula too narrow for them; an operator drawn with its own glyphs ignores them altogether; `contain: layout` doesn't hide a formula's baseline; an `inline-block` whose last content is a block formula sits on its bottom edge rather than the formula's baseline; and a formula in vertical text adds nothing to its container's height.
- The render tree sizes some outermost `<svg>`s and images in ways the new pipeline doesn't (`SVGLayout: where the render tree is wrong`): an `<svg>` with only a view box in a grid is as wide as the grid rather than its area; one with a `min-height` or `min-width` takes the size that limit carries through its ratio in place of the width available; and replaced elements whose `display` is a table part are wrapped in anonymous tables, not inline.
- `RenderFlexibleBox` doesn't flex a column's items in the height size containment gives the container (`contain-intrinsic-size`), so they keep the height of their content. The new pipeline flexes them (`BlockLayout: items flex in the height a size contained fieldset has past its legend`).
- The render tree neither offsets table rows and row groups by `position: relative` nor has them contain absolutely positioned boxes. The new pipeline does both, as CSS Position says (`BlockLayout: relatively positioned table parts`, `BlockLayout: table parts contain absolutely positioned boxes` and `BlockLayout: what overflows rows is scrolled to`).
- In a relatively positioned inline box, the render tree moves blocks but not floats, nor the static positions of fixed boxes, and doesn't count where the blocks go in the scrollable overflow. The new pipeline moves and counts everything in it (`BlockLayout: what's in a relatively positioned inline box moves with it` and `BlockLayout: a sticky inline box moves the blocks and floats in it`).
- `ShouldUseMarginBoxAsBaseline` (`LayoutIntegrationBoxGeometryUpdater.cpp`) gives up on the baseline of a fieldset with a vertical scrollbar, so an inline-block around it sits on its bottom edge. The new pipeline takes the fieldset's own baseline (`BlockLayout: an inline-block takes its baseline from a scrolling fieldset in it`).
- The render tree sizes table cells and columns in ways the new pipeline doesn't (`BlockLayout: table cells' minimum and maximum widths`, `BlockLayout: table columns' minimum and maximum widths` and `BlockLayout: percentages in a vertical table cell`): a cell with `width: min-content` also asks for its content's widest; a vertical cell's `max-width` doesn't limit how narrow its content can get, and percentages in one with a fixed width apply twice; a percentage `max-width` doesn't limit a percentage width; a fixed table layout ignores cells' `min-width` and `max-width`, and a vertical cell's `width`; and columns' and column groups' `min-width` and `max-width` are ignored, as is a column's `width` where a cell has its own or spans several.
- In the render tree, a percentage height in a table cell includes the borders and padding of the box it's on, and resolves in a cell with no height of its own, or a percentage, in a table without one. The new pipeline goes by CSS Tables (`BlockLayout: percentage heights in table cells`).
- The render tree leaves out some quirks: a `nowrap` cell isn't at least as wide as its `width`, images don't stick to what's beside them in a cell, percentage heights in a block with an auto height reach the cell around it, and those in a stretched flex or grid item go past it, and an empty table keeps its borders where one with only a caption or a column loses them. The new pipeline has them (the `BlockLayout` tests of quirks mode).
- The render tree ignores `min-content`, `max-content` and `fit-content` as minimum and maximum heights, and takes `stretch` as auto or its content's height in every height property and as a flex basis. The new pipeline resolves them (`BlockLayout: heights that are their content's`, `BlockLayout: heights that fill their container`, `BlockLayout: flex items sized by keywords`, `BlockLayout: grid items sized by keywords`, `BlockLayout: absolutely positioned boxes sized by keywords` and `BlockLayout: replaced boxes sized by keywords`).
- The render tree clamps a flex item's base size to its minimum and maximum before flexing it, so two items that grow don't share the space as they should. The new pipeline leaves the limits out of it (`BlockLayout: flex items sized by keywords`).
- The render tree takes a table's `width: 0` for auto, ignores a percentage or keyword `max-width` on one with a width, counts a percentage `max-height` of an indefinite height as 0, ignores its `aspect-ratio`, and leaves a `display: table` box's borders and padding out of what a shrink-to-fit container is as wide as; and an absolutely positioned table doesn't shrink to the space after its `left`. The new pipeline does none of it (`BlockLayout: tables sized by keywords`, `BlockLayout: what keyword widths make a shrink-to-fit container` and `BlockLayout: absolutely positioned boxes between insets`).
- A replaced box with an `aspect-ratio` of its own and auto sizes keeps its natural height in the render tree. The new pipeline takes its height from the ratio (`BlockLayout: replaced boxes' sizes`).
- In the render tree, a column flex container with a ratio grows to its items before they shrink; a flex or grid item higher than its ratio makes it is widened by it, though it's stretched across; a column's item is narrowed by its `max-height`, though it's stretched; and a row's item can get narrower than its ratio makes it. The new pipeline does as CSS Sizing says (`BlockLayout: boxes with a ratio in flex containers` and `BlockLayout: boxes with a ratio in grids`).
- The bottom margins of a box's last children collapse with its own in the render tree even if a minimum or maximum height, or a ratio, makes it another height than its content's. The new pipeline drops them, as Chrome does (`BlockLayout: margins below content of another height`).
- The render tree measures what shrinks to fit without the heights that a flex or grid container has given it, and vertical text in it without any, so it's wider or narrower than its content comes to, or 0 wide. The new pipeline measures it in the height it's going to have (`BlockLayout: widths that come from a definite height`).
- A block with `width: fit-content` goes below a float in the render tree rather than narrowing beside it. The new pipeline narrows it (`BlockLayout: boxes beside floats, right to left`).
- The render tree ignores `text-indent` and a float after a margin in the static position of an absolutely positioned box among blocks, puts one perpendicular to its parent off by the wrong margins, and takes the containing block an inline box forms over several `sideways-lr` lines from their tops. The new pipeline places them as CSS Positioned Layout says (`BlockLayout: static positions among blocks`, `BlockLayout: static positions across writing modes` and `BlockLayout: containing blocks of inline boxes over several lines`).
- An absolutely positioned `<svg>` with only a ratio is as wide as its containing block in the render tree, whatever its insets leave. The new pipeline fills what's left (`BlockLayout: absolutely positioned replaced boxes with only a ratio`).
- The render tree doesn't trim the margins of blocks in inline boxes (`margin-trim`); has the lines of one overlap the float beside it once a margin moves it; and leaves one where it was when column breaks push the lines before it down, over them. The new pipeline lays them out as any other blocks (`BlockLayout: blocks in inline boxes are laid out as blocks` and `BlockLayout: blocks in inline boxes match the render tree`).

### Missing

- An unstyled XML document (one with no style sheets, hints or HTML, SVG or MathML elements) is rendered as its text, not as a view of its source or tree.
- `layout_integration::GridLayout::CanUseFor` accepts only single-track spans at explicit unnamed lines and the self-alignments `start`, `flow-start`, `self-start`, `normal` and `stretch`; other grids fall back to `RenderGrid`. Multi-column spans in `ImplicitGrid` are a FIXME.

## Painting

### Bugs

- A dashed rounded border with different widths on each side has its dashes drift from Chrome's along the sides, by a few pixels (FIXME in `BorderPainter::DrawBoxSideFromPath`).
- A diagonal `linear-gradient`'s hard stops fall a device pixel before Chrome's (the `device-scale-images` golden's tiled gradient, and the same at a scale of 1).
- Dashed collapsed table borders share out the junctions between cells slightly differently from Chrome: an edge after a junction starts a few pixels off, so its gaps differ a little (the `tables` and `dashed-borders` goldens).
- A mask's `color-interpolation: linearRGB` is drawn in sRGB (`LegacyRenderSVGResourceMasker`, FIXME), because image buffers have no colour space conversion. The new pipeline converts it (`FragmentPainting: SVG clip paths and masks where the render tree is wrong`).
- A composited mask's or clip path's edge pixels (and those of a turned masked layer) can differ slightly from the whole-page repaint.
- `cross-fade()` parses its full syntax but paints only a blend of two images (FIXMEs in `Images/Computed/ImageConversion.cpp`): a lone image is drawn at full opacity whatever its weight, weights adding up to less than 100% are scaled up instead of leaving the rest transparent, a colour draws nothing, and three or more images draw nothing.
- A custom highlight over the rest of a text node after its `::first-letter` is painted a letter late: `MarkedText::CollectForHighlights` takes the range's offsets into the whole text node as offsets into the rest of its text. The new pipeline counts them from where the rest starts (`FragmentPainting: custom highlights over the rest of a first letter's text start after it`).
- Text clipping its background (`background-clip: text`) leaves the glyphs a custom highlight covers out of the clip: its text clip phase draws the text in its highlights' styles, so a highlight with no colour of its own draws them transparent. The new pipeline clips to all of its glyphs (`FragmentPainting: text clipping its background keeps its glyphs under custom highlights`).
- A first letter and the rest of its text (`RenderTextFragment`) can be selection leaves only if they're editable, so a selection over them leaves them unselected and the block gaps around them are filled over their glyphs, tinting them; a selection starting or ending in such text is a letter out, as highlights are. The new pipeline selects them (`FragmentPainting: a selected first letter and the rest of its text are selected`).
- Selection gaps are filled over generated content (`::before` and `::after` text) inside the selection, in both pipelines: its text isn't selectable, so the blocks it's in count as unselected and the gaps around their neighbours take them in.
- A selection root in a vertical writing mode inside a horizontal block has parts of its selection gaps filled twice, darker than the rest. The new pipeline fills them once (`FragmentPainting: a vertical selection root in a horizontal block fills its gaps once`).
- An outermost `<svg>` whose overflow clips one axis clips both in the render tree; the new pipeline clips each by its own (`FragmentPainting: an svg clips each axis by its own overflow`). The dots the render tree draws for subpaths with no length scale with the shape even when its stroke doesn't (`vector-effect: non-scaling-stroke`), unlike the new pipeline's (`SVGLayout: where the render tree is wrong`). Its stroke bounding boxes (`transform-box: stroke-box`) take in a shape's markers, which SVG 2 leaves out, and the layer it paints a translucent, blended or isolated SVG element in clips the outlines of what's in it, and a shape's own (`FragmentPainting: SVG groups' layers show the outlines in them`).
- `RenderBox::PushContentsClip` clips a text field with `overflow: hidden` to its control clip rather than its padding box, and the control clip reaches as far as the container of its text and decorations, so in a low field its spin button is painted over its borders. The new pipeline clips it to its padding box (`FragmentPainting: a text field clips its decorations by its own overflow`).
- The render tree sizes the canvas's background by the root element's `image-orientation`, even if it comes from `<body>`. The new pipeline goes by the element it comes from (`FragmentPainting: the canvas's background is turned as the element's it comes from`).
- The render tree shows an element's `content` as a broken image if it's a gradient or a `filter()` image, shows no `filter()` images in pseudo-elements, and leaves an `<img>` without its own image when its `content` fails to load. The new pipeline shows them (`FragmentPainting: images as the content of elements match the render tree's`).
- `RenderLayer::ShouldBeSelfPaintingLayer` makes a box with overflow to scroll paint itself after the flow it's in, over in-flow content that follows and overlaps it. The new pipeline paints it with its flow (`FragmentPainting: a scrollable box is painted in its flow under what follows it`).
- On the root element, the render tree filters the view's base background with a `filter` when the page has no background, leaves parts of the view without the canvas's background when a margin goes with a transform or filter, hides that background with `visibility: hidden`, and doesn't apply a `mask` to it. The new pipeline applies the root element's effects to its canvas and nothing else (`FragmentPainting: the root element's effects apply to its canvas`).
- A fixed background in a transformed box stays fixed to the viewport in the render tree. The new pipeline scrolls it with the box, as CSS Transforms says (`FragmentPainting: fixed backgrounds in transformed boxes scroll with them`).
- The render tree leaves what a mask layer's image doesn't cover unmasked by `mask-composite: intersect` and `subtract`, and clips a `mask-clip: no-clip` layer to its border box. A box's `mask-image: url()` to a `<mask>` is drawn as an image (`SVGResourceImage`): by its alpha rather than its luminance, and positioned and tiled as one. SVG elements take only their first mask layer, and only if it refers to a `<mask>`. The new pipeline follows CSS Masking (`FragmentPainting: mask layers combine and clip as specified` and `FragmentPainting: SVG clip paths and masks where the render tree is wrong`).
- The render tree clips an SVG element to a basic shape in its parent's coordinates, before the element's own transform; cuts its strokes off at its bounding box under a `<clipPath>` of several shapes; and clips an inline box within the bounds of all its pieces, whichever box its `clip-path` names. The new pipeline clips in the element's own coordinates, and an inline box as Chrome does (`FragmentPainting: SVG clip paths and masks where the render tree is wrong` and `FragmentPainting: clip paths of inline boxes`).
- In the render tree, an inline box's border image is sliced in the order of its lines even where they run from the right (`direction: rtl`) or the bottom (`sideways-lr`), gradients behind it start at the top in `sideways-lr`, `background-clip: text` paints nothing in vertical text, where `box-decoration-break: clone` doesn't clone border images either, and the lines of the blocks in it count as its pieces. The new pipeline runs images along its own pieces from its inline start (`FragmentPainting: inline boxes' images in vertical and right-to-left text` and `FragmentPainting: an inline box's background leaves out the lines of the blocks in it`).
- The render tree cuts off what a filtered box paints past its own bounds by way of transformed children, filters in it, or an inline box's shadows and outlines, doesn't round the corners of what clips it, and in another filter only filters what shows of it. The new pipeline filters all that the box paints, and clips the result (`FragmentPainting: filters apply to all that their box paints`).
- For an SVG filter on a box, the render tree starts the filter's user space at the page's corner rather than the border box's (its noise and `<feImage>`s too), doesn't zoom its region with the box, takes its box units from the border box alone, places the region of an inline box's at the start of its line, and leaves the box unfiltered if the filter is empty, or if the box is. It hides an SVG element whose filter reference is to nothing or to another element, whose filter shows it in an `<feImage>`, or whose box has no height when its filter's units are that box, and cuts off an `<feImage>`'s transformed element. The new pipeline follows Filter Effects (`FragmentPainting: SVG filters where the render tree is wrong`).
- A filtered inline box in the render tree misplaces the absolutely positioned and fixed boxes in it, and one with `will-change: filter` doesn't contain them. The new pipeline has it contain them as a relatively positioned one does (`FragmentPainting: filtered inline boxes contain positioned boxes`).
- An inline box painted as a layer in the render tree (relatively positioned, or with an opacity, filter, blend mode or mask) leaves out the floats in it; its group ends a pixel above its bottom edge; a blended box in a translucent one is clipped; and a translucent one in a relatively positioned one isn't painted. The new pipeline paints everything in it as part of it (`FragmentPainting: inline boxes painted as layers hold what's in them`).
- The render tree paints the layers of flex and grid items in tree order rather than by `order`. The new pipeline paints them in their order (`FragmentPainting: flex and grid items' layers are painted in their order`).
- The render tree paints a table row's background without the row's offset, and leaves it behind a relatively positioned cell; paints a hidden row's background in its visible cells; and repeats a column's or column group's background image in each of its cells, and softens the edges of a row's in cells between pixels. The new pipeline paints each once, in its own rectangle (`FragmentPainting: table parts where the render tree is wrong`).
- SVG elements that make stacking contexts (an outermost `<svg>`, a `<use>`, an inner `<svg>` that clips, and ones with a `clip-path`) don't isolate the blended elements in them in the render tree, and an outermost `<svg>` with `visibility: hidden` paints none of its visible descendants. The new pipeline does both (`FragmentPainting: SVG's stacking contexts isolate the blending in them` and `FragmentPainting: a hidden svg paints what's visible in it`).
- Two scenes stop the render tree in an assertion, and paint in the new pipeline: a `will-change: opacity` child with a blend mode in an `overflow: hidden` box with elliptical corners (`RenderLayerCompositor::ComputeAncestorClippingStack`), and `backdrop-filter` on a `<foreignObject>` (`RenderView::ComputeVisibleRectsInContainer`).
- A layer (a relatively positioned box, say) in the legend of a fieldset that clips or scrolls its overflow is clipped and scrolled with the fieldset's content, though the legend isn't. The new pipeline leaves it whole (`FragmentPainting: a clipping fieldset leaves the layers in its legend whole`).

### Missing

- There's no software filter path: filters are applied by the host's accelerated backend, or by the graphics context for the ones it can draw. `filter: url()` to an external document is not supported (see *Images and resources*).
- Backdrop filters are drawn only by the compositor: the flattened whole repaint (`View::Record`) doesn't draw them.
- `ImageQualityController::ChooseInterpolationQuality` returns the style's quality or the default: there is no size- or scroll-dependent choice.
- Text painting has no document markers (spelling, grammar), no IME composition painting, no dragged or transparent content and no glyph display list cache. There is no print-backgrounds setting, and font subpixel quantization is a FIXME.
- Render theme parts left out or FIXMEs: `<input type=checkbox switch>`, devolvable widgets, the text area resize corner image, and the system's reduced motion and contrast settings.
- Images changed mid-drag are not updated, and there are no root view rects (`caretRectInRootViewCoordinates`, `editableElementRectInRootViewCoordinates`) for hosts' drop previews.

## Compositing and scrolling

### Missing

- There's no kinetic scrolling or rubber-banding (FIXMEs in `Element`, `FrameView`, `EventHandler`, `Scrollbar`). Scroll positions are whole pixels, so wheel deltas are rounded, and a smooth scroll moves in whole pixels.
- Scroll snapping for touchpads without phases: a touchpad that isn't a precision one (or a host that doesn't take `OnTouchpadPan`) reports its pans as the wheel's notches, each going to the next snap position, so its small deltas page through a mandatory container.
- There are no native scrollbars.
- `VisualViewport` is the layout viewport at the page scale and never scrolls within it, so its `scroll` event never fires (its `resize` does). There are no obscured insets, auto-sizing, base viewport layout size scale factor (FIXME in `VisualViewport.cpp`) or layout viewport separate from the scroll position. Pinch zoom is only the page scale (1 to 5) from the view's gesture recogniser.
- Reference (SVG `url()`) filters are identities on composited layers (`TextureMapper.cpp` converts the other filter functions to `LayerFilter`).
- Repaint counters and creating tiles over several frames are FIXMEs.
- Background images are never composited as a layer's contents (`GraphicsLayer::SupportsContentsTiling` is false), so a box whose only painting is a repeated `background-image` paints every repeat into its backing store. Enabling it needs `TextureMapper::DrawTexture` to repeat textures under `WrapMode::Repeat` (it draws one stretched copy; Render2D's `ImagePattern2D` can repeat them, as long as the image fits in one texture), and `background-repeat: space` spacing passed to the layer (`RenderLayerBacking::UpdateDirectlyCompositedBackgroundImage` passes only the tile size and phase).
- The compositor has no event or interaction regions, layer flush throttling, model or separated layers, or HDR and wide gamut backings (`ContentsFormat` is RGBA8 only). The fixed root background layer is never composited, and the host's compositing policy under memory pressure is a FIXME.

## Text and fonts

### Missing

- Colour glyphs from bitmap strikes (`CBDT`) are drawn at their strike's size, unscaled, while COLR glyphs scale. Large colour glyphs stay bitmaps.
- A colour glyph's layers in the foreground colour (`CPAL` entry `0xFFFF`) are drawn black, FreeType's default, rather than in the text's colour (`FontFace::Rasterise` sets no foreground colour). The atlas would need to key colour glyphs by that colour.
- `FontLocale` resolves every Han locale to `zh-hans` unless the host sets the user's languages (`i18n::OverrideUserPreferredLanguages`), as there's no system language preference.
- Right-to-left scripts other than Arabic and Hebrew (Syriac, Thaana, N'Ko and so on) have no bundled font and work only if the host registers one. Kashida justification is not done.
- Web fonts: font collections (the item in a collection is not selectable), and a font parsing policy (safe font parser, trusted types) are missing. Font loading has no settings: installed fonts are always allowed and load completions are never ignored.
- Text search (`findPlainText`, `SearchBuffer`) is absent. The text iterator does not traverse the flat tree or emit text placeholders (FIXMEs in `TextIterator.cpp`).

## Images and resources

### Missing

- External reference filters (`filter: url(doc.svg#f)`) are not loaded or watched (FIXME in `RenderLayerFilters.cpp`). Nor are those in `filter()` images (FIXME in `StyleFilterImage.cpp`), where the new pipeline doesn't support `url()` at all yet, and draws nothing for an image with one.
- `CachedResource` has no preloads, priorities or streaming and partial data; a resource decodes only once all its data has arrived. `CachedResourceLoader` loads images, fonts and style sheets only; other types, request counting and loads that do not delay the load event are FIXMEs. `MemoryCache` has one LRU list. `SharedBuffer` is one contiguous immutable buffer.
- Without a work queue from the host, every frame decodes on the main thread as it's drawn. Images still decoding aren't redrawn synchronously for a host's snapshot (`invalidateImagesWithAsyncDecodes`; FIXMEs in `Frame.cpp`, `RenderImage.cpp` and `BackgroundPainter.cpp`).
- Animated images (GIF, APNG, animated WebP) have no `allowsAnimation` override or system animation controls, and no controls for suspended documents or off-screen views.
- Images are sRGB only: ICC profiles are ignored (FIXME in `PNGImageDecoder.cpp`), and there is no HDR, headroom or gain map support. `NativeImage` has no colour spaces.
- Orientation is applied to the pixels, not by drawing. `GraphicsContext`'s default `DrawImageBuffer` and `DrawPattern` for image buffers draw nothing (FIXMEs in `GraphicsContext.cpp`: `nativeImageForDrawing`).
- An SVG image takes the dark appearance of what shows it when its document is made, and doesn't follow it when the appearance changes later. The page of an SVG image has no loader strategy, so it loads only `data:` URLs.
- Drags: no drag icon for a dragged image's file (`CreateDragImageIconForCachedImageFilename` returns none), the response's suggested filename is not parsed, and there are no text indicators or visible paths. `PasteboardImage` and `SelectionData` carry no image, so nothing prefers images' types when pasting.

## MathML

### Missing

- Negative leading and trailing operator spaces, negative `lspace` on `<mpadded>` and negative `<mspace>` widths are not implemented (FIXMEs). Operator spacing is not applied to the whole embellished operator, and the dictionary does not accept multi-character operators.
- Percentages in some MathML lengths are not resolved (FIXMEs in `RenderMathMLBlock.cpp`).
- An operator whose assembly font is missing returns without painting.

## Canvas

### Missing

- Without a host device (Krystal.Web's tests, or a view before its first paint), `getImageData` and other readbacks return transparent black, and `createPattern` of a canvas throws `InvalidStateError`.
- Drawing is sRGB with 8 bits a channel. `display-p3` is accepted and drawn as sRGB; `rgba-float16` `ImageData` reads and writes 8 bits a channel (no `Float16Array`); `PixelFormat` has RGBA8, BGRX8 and BGRA8 only. The `alpha` context setting is accepted but ignored (the context is always transparent).
- `ImageBitmap` and `OffscreenCanvas` are not `CanvasImageSource`s. `createImageBitmap`, `OffscreenCanvas`, `ImageBitmapRenderingContext`, `PaintRenderingContext2D`, WebGL and WebGPU contexts do not exist, and there are no context loss events.
- A canvas copy and every readback wait for the GPU.

## Editing and selection

### Bugs

- `Pasteboard::CanSmartReplaceContents()` is false for the system clipboard, because the smart-paste type is neither written nor read; smart replace only works within a `SelectionData` carried by a drag.

### Missing

- Formatting commands are absent: bold, italic and the rest of the `styleWithCSS` family, lists, indent and outdent, format block, links, remove format. Tab spans are absent with them. The `MakeTextWritingDirection*` commands apply styles but report no state.
- Paste does not render the fragment in a staging document to take its text as rendered and drop invisible content (`ReplacementFragment`). `MarkupAccumulator` does not resolve URL attributes against the base URL, and the markup sanitiser's staging page has no dark appearance.
- Bidi-aware pasting (matching each pasted paragraph's direction) and the bidi contiguity helpers (`AdjustToVisuallyContiguousRange` and relatives) are absent.
- `EditorClient` is only the selection, clipboard permission, undo/redo, composition and text-field hooks. It has no `shouldInsertText`/`shouldDeleteRange`/`shouldBeginEditing`/`shouldApplyStyle` delegates, so the host cannot veto or observe edits, and no spelling, grammar or text-checking, autocorrection or autofill hooks.
- The drag caret, the overtype block cursor, caret browsing's focusing of the anchor the caret is in, stopping the blink while typing, beeping on empty cuts and deletes, and spatial navigation's use of the caret are absent.
- Image documents and writing images to the pasteboard are absent.
- Input methods are IMM32 only. TSF features (reconversion, inline handwriting, speech), writing suggestions, `inputmode`, `ime-mode` and an on-screen keyboard are not supported. The page draws no candidate list and the host is not told the candidates; the IME draws its own windows.
- Dragging a selection out to other applications is not supported.

## Input and events

### Missing

- Context menus are not built: only the `contextmenu` event is dispatched, and there is no keyboard (menu key) route to it (`sendContextMenuEventForKey`).
- Wheel: `PlatformWheelEvent` has no velocities or inverted directions. A precision touchpad's pans come with their phases and momentum (DirectManipulation in Krystal.PAL), but not its pinches or swipes. A touch's pans (`EventHandler::HandleTouchScroll`) have no phases, so don't latch as a touchpad's do: they chain on to the next scroll box mid-gesture, as the wheel does.
- Drag and drop: colour drags and drops are absent. Touch and pen drags are not done (pointer events cancel when a drag starts).
- Sequential focus navigation does not handle moving the focus out to the host, and wraps at the end of the document. Focusable areas do not include scrollable regions or draggable elements (FIXMEs in `FocusAlgorithms.cpp`).
- Touch: touch event emulation from the mouse is absent. Touch `pointermove` events do not carry the delta since the last event.
- `IsDraggableLink` is a local check (an HTML link with `href`, not editable); the editable-link-behaviour setting is absent.

## Loading, navigation and history

### Missing

- Responses can't be streamed: the main resource arrives whole on a networking task, and the loader strategy has no cancellation or synchronous loads (FIXME in `LoaderStrategy.hpp`).
