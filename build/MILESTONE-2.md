# Milestone 2 — WebGL graphics: status & blockers

## Summary

**Milestone 1 (headless numeric Octave) is complete and shipping.** The
interpreter, its m-file library and the Fortran-backed linear algebra build,
link, and pass all tests. `octave.wasm` is usable today for a text / numeric
playground.

**Milestone 2 (rendering plots to a browser canvas) is blocked.** All the
supporting infrastructure is built and committed, but in-browser pixel
rendering does not work and needs an architecture change (see "Recommended
path"). The numeric build is unaffected by any of this.

## What works

- FreeType and Mesa GLU cross-compiled to wasm.
- Octave's `opengl_renderer` (`gl-render.cc`) and `ft-text-renderer.cc`
  compile and link into `octave.wasm` (configure patched to allow the renderer
  without a Qt/FLTK GUI toolkit).
- A custom `webgl` graphics toolkit (`octave-patches/webgl-graphics-toolkit.cc`,
  appended to `gl-render.cc`) compiles in, auto-registers as the default
  toolkit, and `plot` / `drawnow` / `figure` run without crashing.
- The FreeFont set ships in the runtime tree for axis text.
- A browser demo (`demo/`) and a headless-Chrome render test
  (`test/render-test.mjs`) are wired up.
- All 9 numeric + toolkit node tests pass (`test/test.mjs`).

## What does not work

**In-browser pixel rendering.** Drive the renderer against a real `<canvas>`
(via `demo/` or `test/render-test.mjs`) and it aborts inside emscripten's
`LEGACY_GL_EMULATION`.

## How the blocker was found

Task 9's tests ran in **headless Node, which has no `<canvas>`** — so the
toolkit's `make_context_current` returned false and `redraw_figure` was a
**no-op**. Those tests proved registration and "doesn't crash", but never
exercised a single line of actual rendering. Task 10's render test, in real
headless Chrome, was the first time anything drew — and that is when the
`LEGACY_GL_EMULATION` failures surfaced.

## The blocker chain

Issues hit while driving the real renderer, in order:

1. **`getCurTexUnit` reads null** — `GLImmediate.init()` (the emulation's
   per-context setup) only runs from a callback for emscripten's *default*
   canvas context. *Fixed:* the toolkit forces `GLImmediate.init()`.
2. **`GLImmediate.init()` early-returns** because `Browser.useWebGL` is false
   for a directly-created context. *Fixed:* the toolkit forces the flag.
3. **`missing function: glColor3dv`** and ~30 other fixed-function GL entry
   points absent from `LEGACY_GL_EMULATION` (double-precision immediate-mode
   calls, selection, display lists). *Fixed:* compatibility shims in
   `octave-patches/webgl-graphics-toolkit.cc`.
4. **`numVertices must be an integer` at `glEnd`** — emscripten's immediate-mode
   emulation cannot reproduce Octave's `glBegin`/`glVertex`/`glEnd` vertex
   pattern: the per-vertex stride desyncs. **NOT fixed — this is the wall.**
   `GL_UNSAFE_OPTS=0` did not resolve it.

(Separately, a wasm-only f2c bug surfaced and *was* fixed — libf2c's
`s_cat`/`s_copy` are declared `int`-returning by f2c but defined `void`;
wasm's strict typing trapped the mismatched call. This had been silently
breaking `inv()` and more in the numeric build too — see `build-lapack.sh`.)

## Root cause

Octave's `opengl_renderer` is written against **fixed-function, immediate-mode
OpenGL** (`glBegin`/`glVertex`/`glEnd`, the matrix stack, `glLight`). WebGL /
GLES has no fixed-function pipeline at all. emscripten's `LEGACY_GL_EMULATION`
is a partial, explicitly-unreliable bridge — its own runtime banner says
*"a collection of limited workarounds, do not expect it to work."* It cannot
faithfully run a renderer as substantial as Octave's. This was the central
risk flagged when Milestone 2 began.

## Recommended path forward — OSMesa

Replace `LEGACY_GL_EMULATION` with **OSMesa** — Mesa's off-screen renderer,
which rasterises a *complete* OpenGL (fixed-function included) **in software
into a memory buffer**. No GPU, no WebGL, no emulation.

- Octave's `opengl_renderer` runs **unmodified** — OSMesa implements every call
  it makes, so the whole `numVertices` class of bug cannot occur.
- The toolkit calls `OSMesaCreateContext` + `OSMesaMakeCurrent(ctx, buf, …)`;
  Octave draws straight into `buf`, which *is* the finished RGBA image.
- The browser side becomes trivial — `putImageData` onto a 2D canvas, or one
  texture upload for a WebGL canvas.
- Works in **Node and any browser** — nothing needs WebGL, so the CI render
  test becomes ordinary too.
- This is Octave's *own* intended headless mechanism (Octave supports OSMesa
  offscreen rendering for `print`).

**Cost:** building Mesa's OSMesa (software `swrast`/`softpipe` path) to wasm is
a substantial dependency build (Mesa is large, meson-based). Software
rasterisation is CPU-bound but more than fast enough for static plots.

## Alternatives

- **Keep patching `LEGACY_GL_EMULATION`** — incremental but open-ended; no
  guarantee it converges, given the emulation's own disclaimer.
- **Rewrite `gl-render.cc` onto GLES2 shaders** — GPU-fast and "correct", but
  rewrites Octave's renderer; a project in its own right.

## Resuming this work

- Toolkit: `octave-patches/webgl-graphics-toolkit.cc` (appended to
  `gl-render.cc` by the Dockerfile; installer called from a patched
  `interpreter::initialize()`).
- Demo + harness: `demo/index.html`, `demo/serve.mjs`, `test/render-test.mjs`.
- For OSMesa: add a Mesa→wasm build stage to the `Dockerfile`, drop the
  `LEGACY_GL_EMULATION` / `-lGL` / GL-shim machinery, and rework the toolkit's
  `make_context_current` to `OSMesaCreateContext` / `OSMesaMakeCurrent`.
