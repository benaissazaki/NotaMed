// The look of the printed guides: the app's fonts, logo and star, in thin black lines on
// white, so that they come out well on any office laser printer.

#let line-grey = luma(150)

// The logo in outline: the heartbeat that forms the N (see tools/logo/make_logo.py).
#let mark(size) = box(width: size, height: size, {
  let u = size / 512
  let p(x, y) = (x * u, y * u)
  let trace(width, ..points) = place(top + left, curve(
    stroke: (paint: black, thickness: width * u, cap: "round", join: "round"),
    curve.move(points.pos().first()),
    ..points.pos().slice(1).map(q => curve.line(q)),
  ))
  place(top + left, rect(width: size, height: size, radius: size * 0.23, stroke: 0.9pt))
  trace(18, p(72, 300), p(168, 300))
  trace(18, p(344, 212), p(440, 212))
  trace(50, p(168, 300), p(168, 132), p(344, 380), p(344, 212))
})

// The 8-point zellige star.
#let star(size, stroke: 0.5pt + line-grey) = box(width: size, height: size, {
  let r = size / 2
  let inner = r * calc.cos(45deg) / calc.cos(22.5deg)
  let points = range(16).map(i => {
    let a = -90deg + i * 22.5deg
    let d = if calc.even(i) { r } else { inner }
    (r + d * calc.cos(a), r + d * calc.sin(a))
  })
  place(top + left, polygon(stroke: stroke, ..points))
  place(center + horizon, circle(radius: size * 0.21, stroke: stroke))
})

#let display(size, body) = text(font: "Fraunces", size: size, weight: 600, body)

#let guide(title: "", subtitle: "", size: 10.5pt, body) = {
  set document(title: "NotaMed - " + title)
  set page(
    paper: "a4",
    margin: (x: 18mm, top: 15mm, bottom: 16mm),
    footer: context {
      set text(size: 8.5pt)
      line(length: 100%, stroke: 0.4pt)
      v(-6pt)
      grid(columns: (1fr, auto), [NotaMed · #title],
        [Page #counter(page).display() sur #counter(page).final().first()])
    },
  )
  set text(font: "Inter", size: size, lang: "fr", region: "FR")
  set par(leading: 0.62em, spacing: 0.85em)
  set list(marker: [–], spacing: 0.65em)
  set enum(spacing: 0.7em, numbering: n => strong[#n.])
  show raw: set text(font: "DejaVu Sans Mono", size: 1.08em)
  // What is written on the screen, in the technical sheet.
  show emph: set text(style: "normal", weight: 600)
  show heading.where(level: 1): it => block(above: 1.35em, below: 0.75em, sticky: true, {
    grid(columns: (auto, 1fr), column-gutter: 7pt, align: horizon,
      star(13pt, stroke: 0.9pt + black), display(15pt, it.body))
  })
  show heading.where(level: 2): it => block(above: 1.1em, below: 0.6em, sticky: true,
    text(size: size, weight: 700, it.body))

  grid(columns: (auto, 1fr, auto), column-gutter: 12pt, align: horizon,
    mark(15mm),
    { display(25pt, title); v(-13pt); text(size: 11pt, subtitle) },
    star(19mm))
  v(1pt)
  line(length: 100%, stroke: 1.2pt)
  body
}

// A framed note for what must not be missed.
#let important(body) = block(width: 100%, inset: 9pt, radius: 7pt, stroke: 1.4pt, breakable: false, body)

// A step's number, as on the screenshots.
#let badge(n) = box(baseline: 22%, circle(radius: 6.3pt, fill: black,
  align(center + horizon, text(fill: white, size: 8.5pt, weight: 700, str(n)))))

#let steps(..items) = grid(columns: (auto, 1fr), column-gutter: 8pt, row-gutter: 10pt,
  ..items.pos().enumerate().map(((i, item)) => (box(height: 0.7em, move(dy: -2pt, badge(i + 1))), item)).flatten())

#let pairs(columns: (auto, 1fr), ..cells) = table(
  columns: columns, inset: (x: 0pt, y: 5pt), column-gutter: 12pt,
  stroke: (x, y) => (top: if y > 0 { 0.4pt + line-grey }),
  ..cells)

#let checkbox = box(width: 9pt, height: 9pt, baseline: 10%, radius: 2pt, stroke: 0.8pt)

// A screenshot of images/, with the steps' numbers at `marks`: (number, x, y), x and
// y in fractions of it.
#let shot(name, width, marks: ()) = {
  let picture = image("images/" + name + ".png", width: width)
  box(radius: 5pt, stroke: 0.8pt + line-grey, {
    box(radius: 5pt, clip: true, picture)
    context {
      let size = measure(picture)
      for (n, x, y) in marks {
        place(top + left, dx: x * size.width - 7pt, dy: y * size.height - 7pt,
          circle(radius: 7pt, fill: black, stroke: 1.2pt + white,
            align(center + horizon, text(fill: white, size: 9pt, weight: 700, str(n)))))
      }
    }
  })
}
