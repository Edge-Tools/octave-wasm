octave-wasm — Corresponding Source mirror
==================================================

This repository publishes the Corresponding Source for the WebAssembly
build of octave (license: GPL-3.0-or-later) used in edgetools.io.

Contents
  build/      our build recipe: Dockerfile + helper scripts/config/patches.
              Rebuild with:  docker build build/
  upstream/   the exact upstream source archive(s) the build fetched,
              byte-identical and sha256-verified (see below).

Upstream sources:
  clapack.tgz
    https://www.netlib.org/clapack/clapack.tgz
    sha256 6dc4c382164beec8aaed8fd2acc36ad24232c406eda6db462bd4c41d5e455fac
  lapack.tgz
    https://www.netlib.org/lapack/lapack-3.1.1.tgz
    sha256 e4c335b30b4394f9620d60818319ff12af2aea63827515e9f7e62b88dff7a02a
  pcre2.tar.gz
    https://github.com/PCRE2Project/pcre2/releases/download/pcre2-10.45/pcre2-10.45.tar.gz
    sha256 0e138387df7835d7403b8351e2226c1377da804e0737db0e071b48f07c9d12ee
  freetype.tar.xz
    https://download.savannah.gnu.org/releases/freetype/freetype-2.14.3.tar.xz
    sha256 36bc4f1cc413335368ee656c42afca65c5a3987e8768cc28cf11ba775e785a5f
  glu.tar.xz
    https://archive.mesa3d.org/glu/glu-9.0.3.tar.xz
    sha256 bd43fe12f374b1192eb15fe20e45ff456b9bc26ab57f0eee919f96ca0f8a330f
  octave.tar.xz
    https://ftp.gnu.org/gnu/octave/octave-11.1.0.tar.xz
    sha256 8b3e2d0ec1809e8a2bed11de779014b6eb6a469c0caad1b339d29a6126e3cb6a
