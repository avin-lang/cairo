# cairo

[Cairo](https://cairographics.org) 1.18 for [Avin](https://github.com/avin-lang/avin): 2D drawing on
images in memory, written out as PNG files, and on PDF and SVG documents. The package binds Cairo's
C library directly through Avin's C bindings, which check every binding against Cairo's own headers
when the program is built.

## Installing Cairo

The package finds Cairo with `pkg-config` (the modules `cairo`, `cairo-pdf`, `cairo-svg` and
`cairo-ft`), and FreeType through the `freetype` package (the module `freetype2`):

- macOS: `brew install cairo freetype`
- Debian and Ubuntu: `apt install libcairo2-dev libfreetype-dev`

## Using it

The package needs Avin 0.0.83 or later. Name it in your package's `avin.hocon`:

```hocon
dependencies {
  cairo { git = "github.com/avin-lang/cairo", version = "0.1.4" }
}
```

and import from the module `dev.avinlang.cairo`.

## An example

Three translucent squares over a black cross, written to `setsourcergba.png`:

```avin
import dev.avinlang.cairo.{Argb32, CairoError, imageSurface}

draw(path: string) -> Result[unit, CairoError] =
  val surface = imageSurface(Argb32, 120, 120)?
  val cr = surface.context()?
  cr.scale(120, 120)
  cr.setSourceRgb(0, 0, 0)
  cr.moveTo(0, 0)
  cr.lineTo(1, 1)
  cr.moveTo(1, 0)
  cr.lineTo(0, 1)
  cr.setLineWidth(0.2)
  cr.stroke()
  cr.rectangle(0, 0, 0.5, 0.5)
  cr.setSourceRgba(1, 0, 0, 0.80)
  cr.fill()
  cr.rectangle(0, 0.5, 0.5, 0.5)
  cr.setSourceRgba(0, 1, 0, 0.60)
  cr.fill()
  cr.rectangle(0.5, 0, 0.5, 0.5)
  cr.setSourceRgba(0, 0, 1, 0.40)
  cr.fill()
  cr.status()?
  surface.writeToPng(path)

main()
  draw("setsourcergba.png") match
    Ok(_) -> println("wrote setsourcergba.png")
    Err(e) -> println(s"cairo: ${e.message}")
```

## Typesetting an example

A word drawn from a font file by its glyphs, in a PDF document held in memory. `showTextGlyphs` tells
the document which text the glyphs draw, so it can be searched and copied; a group is drawn as one, here
at a third of its strength. The program also imports the `freetype` package, which its own
`avin.hocon` names beside `cairo`:

```avin
import avin.c.ByteView
import avin.fs

import dev.avinlang.cairo.{
  CairoError, Glyph, Status, Success, TextCluster, fontFace, pdfSurfaceTo, scalingMatrix
}

import dev.avinlang.freetype.{Face, library}

typeset(face: Face, word: string) -> Result[Array[byte], CairoError] =
  val out = Buffer[byte]()

  collect(chunk: ByteView) -> Status =
    out.appendAll(chunk.copy())
    Success

  val pdf = pdfSurfaceTo(collect, 200, 100)?
  val cr = pdf.context()?
  cr.setFontFace(fontFace(face)?)
  cr.setFontMatrix(scalingMatrix(24, 24))
  val glyphs = Buffer[Glyph]()
  val clusters = Buffer[TextCluster]()
  var x = 20.0
  for c in word.chars
    val glyph = Glyph(long(face.charIndex(c)), x, 60)
    glyphs.append(glyph)
    clusters.append(TextCluster(c.toString.byteLength, 1))
    x += cr.glyphExtents([glyph]).xAdvance
  cr.showTextGlyphs(word, glyphs.toArray(), clusters.toArray())
  cr.pushGroup()
  cr.rectangle(20, 66, x - 20, 4)
  cr.fill()
  cr.popGroupToSource()
  cr.paintWithAlpha(0.33)
  cr.showPage()
  cr.status()?
  pdf.finish()?
  Ok(out.toArray())

main(args: Vector[string])
  val lib = library().getOrElse(fail("no FreeType library"))
  val face = lib.openFace(args(0)).getOrElse(fail(s"cannot open ${args(0)}"))
  typeset(face, "Avin") match
    Ok(pdf) -> println(s"${pdf.length} bytes, written: ${fs.writeBytes("word.pdf", pdf).isOk}")
    Err(e) -> println(s"cairo: ${e.message}")
```

## A photograph in a document

A PDF that holds a JPEG file byte for byte, not compressed a second time. The file is attached to an
image surface of its size, whose pixels are drawn only where the data cannot be embedded:

```avin
import avin.c.ByteView

import dev.avinlang.cairo.{
  CairoError, Rgb24, Status, Success, imageSurface, mimeJpeg, pdfSurfaceTo
}

photoPdf(jpeg: Array[byte], width: int, height: int) -> Result[Array[byte], CairoError] =
  val image = imageSurface(Rgb24, width, height)?
  image.setMimeData(mimeJpeg, jpeg)?
  val out = Buffer[byte]()

  collect(chunk: ByteView) -> Status =
    out.appendAll(chunk.copy())
    Success

  val pdf = pdfSurfaceTo(collect, 595, 842)?
  val cr = pdf.context()?
  cr.setSourceSurface(image, 72, 72)
  cr.paint()
  cr.showPage()
  cr.status()?
  pdf.finish()?
  Ok(out.toArray())
```

## What is bound

- **Surfaces**: `imageSurface(format, width, height)`, `pdfSurface(path, width, height)` and
  `svgSurface(path, width, height)`, each answering `Err` with Cairo's failure; `imageSurfaceOver(block,
  format, width, height, stride)`, a surface drawing straight into an `avin.c.ByteBlock` that it keeps
  alive as long as Cairo holds the surface (`Err` with Cairo's own status for a size or stride it
  refuses, and for a block shorter than `height * stride` or a negative stride, which would take Cairo
  outside the block); an image surface's `pixels()`, its bytes as a writable view valid
  from the `flush` it makes until the surface is used again (`markDirty` and `markDirtyRectangle`
  tell Cairo of what was written, and close the view); a context's `setSourceSurface`; an image surface's
  `width`, `height`, `stride` and `format`; `writeToPng`, `flush`, `finish` and `showPage`;
  `toPng()`, the PNG image in memory as an `Array[byte]`, and `imageSurfaceFromPng(bytes)`, an image
  surface read back from one (`Err` for bytes that are not a PNG image); and a PDF
  surface's `restrictToVersion`, `setSize`, `setMetadata`, `setCustomMetadata`, `setPageLabel`,
  `setThumbnailSize` and `addOutline`. `formatStrideForWidth` gives the row stride of any format.
- **Encoded images on a surface**: `setMimeData(type, bytes)` attaches a JPEG file (`mimeJpeg`), or
  data of type `mimeJp2`, `mimePng`, `mimeUri` or `mimeUniqueId`, which a PDF or SVG surface embeds as it
  is where the surface is painted on it; `mimeData` reads it back, `clearMimeData` takes it away and
  `supportsMimeType` says what a surface can embed. Cairo has a copy of its own, freed when the last
  thing using it is done. Drawing on the surface drops the data.
- **Contexts**, made by `Surface.context()`: `save` and `restore`; `setSourceRgb`, `setSourceRgba`,
  `setSource` and `source`; `setLineWidth` and `lineWidth`; the path (`newPath`, `moveTo`, `lineTo`,
  `rectangle`, `arc`, `closePath`, `hasCurrentPoint`, `inFill`, `inStroke`); `stroke`, `fill` and
  `paint`, and the `_preserve` forms; `translate`, `scale` and `rotate`; text with
  `selectFontFace`, `setFontSize` and `showText`; `tagBegin` and `tagEnd` for a PDF's structure;
  `target`; and `showPage`.
- **Enumerations**, each a type of variants: `Status` (with `describe`), `Format`, `Content`,
  `Operator`, `Antialias`, `FillRule`, `LineCap`, `LineJoin`, `Extend`, `Filter`, `FontSlant` and
  `FontWeight`. A context's `setOperator`, `setAntialias`, `setFillRule`, `setLineCap` and
  `setLineJoin` take them and `operator`, `antialias`, `fillRule`, `lineCap` and `lineJoin` answer
  them; a pattern has `setExtend`, `extend`, `setFilter` and `filter`; a surface has `content`; and
  `statusKind()` answers a context's, surface's or pattern's status as a `Status`.
- **Geometry on a context**: `currentPoint`; `userToDevice`, `deviceToUser` and their `_Distance`
  forms; `fillExtents`, `strokeExtents`, `pathExtents` and `clipExtents`; `inClip`, `clip`,
  `clipPreserve` and `resetClip`; and `setDash`, `dashCount` and `dash`, the pattern and offset read
  back.
- **Patterns**: `solidRgb`, `solidRgba`, `linearGradient` and `radialGradient`, with
  `addColorStopRgb` and `addColorStopRgba`.
- **Matrices**: `Matrix` mirrors `cairo_matrix_t`, made by `matrix`, `identityMatrix`,
  `translationMatrix`, `scalingMatrix` and `rotationMatrix`, with `translate`, `scale`, `rotate`,
  `invert` (`Err` with `InvalidMatrix` for a singular one), `multiply`, `transformPoint` and
  `transformDistance` answering new values. A context has `matrix`, `setMatrix`, `transform` and
  `identityMatrix`, and a pattern `matrix` and `setMatrix`.
- **Text measures and glyphs**: `TextExtents`, `FontExtents`, `Rectangle` and `Glyph` mirror Cairo's
  structs; a context has `textExtents`, `fontExtents`, `glyphExtents`, `showGlyphs` and `glyphPath`
  (glyph arrays of any length, none included), `fontFace`, `setFontFace`, `setFontOptions` and
  `scaledFont`.
- **Fonts**: `fontOptions()` with the antialias, `SubpixelOrder`, `HintStyle` and `HintMetrics` options
  getting and setting, `merge`, `copy`, `equal` and `hash`; `toyFontFace`; and `scaledFont(face,
  fontMatrix, ctm, options)` with `extents`, `textExtents`, `glyphExtents`, `fontFace`, `fontMatrix`,
  `ctm` and `scaleMatrix`; and turning text into glyphs, `textToGlyphs(text, x, y)` answering the
  glyphs ready for `showGlyphs`, and `textToGlyphsAndClusters` a `ShapedText` that adds the
  `TextCluster`s mapping them back to the text's bytes and whether they run backward.
- **FreeType faces**: `fontFace(face, loadFlags)` makes a font face from a `Face` of the
  [`freetype`](https://github.com/avin-lang/freetype) package, which this package depends on, so a
  glyph's `index` is the face's own glyph index and text shaped against the face is drawn by
  `showGlyphs` as shaped. The font face keeps the `Face` for as long as Cairo has it, whichever of a
  context, a scaled font or the handle lets go last. `showTextGlyphs(text, glyphs, clusters,
  backward)` draws glyphs and tells a PDF the text they draw; `setScaledFont`, `setFontMatrix` and
  `fontMatrix` choose the font on a context; and font options' `setVariations("wght=600")`,
  `variations` and `clearVariations` draw a variable font along its axes.
- **Masks, groups and surface patterns**: `mask(pattern)` and `maskSurface(surface, x, y)`;
  `pushGroup`, `pushGroupWithContent`, `popGroup` (a `Pattern`), `popGroupToSource` and
  `groupTarget`; `paintWithAlpha`; and `surfacePattern(surface)`.
- **More of the path and the line**: `newSubPath`, `arcNegative`, `relMoveTo`, `relLineTo` and
  `relCurveTo`; `setMiterLimit` and `miterLimit`; `setTolerance` and `tolerance`; and a surface's
  `setDeviceScale`, `deviceScale`, `setDeviceOffset` and `deviceOffset`.
- **PDF documents through a function**: `pdfSurfaceTo(write, width, height)` gives `write` each run of
  the document's bytes as an `avin.c.ByteView`, valid during the call, in place of a file. `write`
  answers `Success`, or `WriteError` for bytes it could not take, which `finish` then answers. The
  document is complete after `finish()`, or the surface's `close()`; one collected with neither called
  never gets its end.
- **Recording surfaces**: `recordingSurface(content, extents)` (unbounded for `None`), and
  `inkExtents` and `extents` on a surface.
- **Paths**: `copyPath` and `copyPathFlat` answer a `Path` of typed `Segment`s (`MoveTo`, `LineTo`,
  `CurveTo`, `ClosePath`), or `Err`; `curveTo` adds a curve, `appendPath` adds a copied path back, and
  `copyClipRectangleList` answers the clip as a `Vector[Rectangle]`, or `Err` (`ClipNotRepresentable`
  for a clip that is not device-aligned rectangles). Cairo's path and rectangle list are walked once
  and freed by the collector with their handles; a path's `raw()` data answers each header's
  `PathDataType` (`Move`, `Line`, `Curve`, `Close`).
- `version()` and `versionString()`.

Surfaces, contexts and patterns are handles on Cairo's counted objects: each is given back to Cairo
when it is collected, or at once by `close()`. A context holds its surface, and a context painting
with a pattern holds the pattern, so either lives as long as anything draws with it.

Cairo keeps a failure on the object it happened to, which then ignores what it is told; `status()`
answers it on any surface, context or pattern, the functions that make one answer it at once, and
`writeToPng` and `finish` answer it before and after they write.

## Testing

```
avin test
```

The tests write their files into temporary directories and read them back: PNG headers for the
size, depth and colour type of what was drawn, PNG images in memory read back pixel for pixel, and PDF and SVG documents for their headers,
metadata, outlines, page labels and structure. The FreeType tests draw with PT Sans and Quicksand, each
with its SIL Open Font License beside it under `tests/fonts`.
