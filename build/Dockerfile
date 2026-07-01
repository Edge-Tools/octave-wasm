FROM emscripten/emsdk:5.0.7 AS builder

SHELL ["/bin/bash", "-c"]
ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
      f2c gcc g++ make autoconf automake libtool libtool-bin pkg-config \
      bison flex gperf perl git xz-utils file ca-certificates \
    && apt-get clean && rm -rf /var/lib/apt/lists/*

ENV PREFIX=/opt
ENV PKG_CONFIG_PATH=${PREFIX}/lib/pkgconfig
ENV EM_PKG_CONFIG_PATH=${PREFIX}/lib/pkgconfig
ENV F2C_PREFIX=${PREFIX}

ENV CFLAGS="-O2"
ENV CXXFLAGS="-O2 -fexceptions"

WORKDIR /src

COPY scripts/emf77 /usr/local/bin/emf77
COPY scripts/build-lapack.sh /usr/local/bin/build-lapack.sh
COPY scripts/build-glu.sh /usr/local/bin/build-glu.sh
RUN chmod +x /usr/local/bin/emf77 /usr/local/bin/build-lapack.sh /usr/local/bin/build-glu.sh

ADD https://www.netlib.org/clapack/clapack.tgz clapack.tgz
ADD https://www.netlib.org/lapack/lapack-3.1.1.tgz lapack.tgz
RUN echo "6dc4c382164beec8aaed8fd2acc36ad24232c406eda6db462bd4c41d5e455fac  clapack.tgz" | sha256sum -c - \
    && echo "e4c335b30b4394f9620d60818319ff12af2aea63827515e9f7e62b88dff7a02a  lapack.tgz" | sha256sum -c - \
    && tar -xzf clapack.tgz && tar -xzf lapack.tgz \
    && rm clapack.tgz lapack.tgz \
    && build-lapack.sh

ARG PCRE2_VERSION=10.45
ADD https://github.com/PCRE2Project/pcre2/releases/download/pcre2-${PCRE2_VERSION}/pcre2-${PCRE2_VERSION}.tar.gz pcre2.tar.gz
RUN echo "0e138387df7835d7403b8351e2226c1377da804e0737db0e071b48f07c9d12ee  pcre2.tar.gz" | sha256sum -c - \
    && tar -xzf pcre2.tar.gz && rm pcre2.tar.gz && cd pcre2-${PCRE2_VERSION} \
    && emconfigure ./configure --host=wasm32-unknown-emscripten --prefix=${PREFIX} \
        --disable-shared --enable-static --disable-jit --enable-pcre2-8 \
    && emmake make -j"$(nproc)" install

ARG FREETYPE_VERSION=2.14.3
ADD https://download.savannah.gnu.org/releases/freetype/freetype-${FREETYPE_VERSION}.tar.xz freetype.tar.xz
RUN echo "36bc4f1cc413335368ee656c42afca65c5a3987e8768cc28cf11ba775e785a5f  freetype.tar.xz" | sha256sum -c - \
    && tar -xJf freetype.tar.xz && rm freetype.tar.xz && cd freetype-${FREETYPE_VERSION} \
    && emcmake cmake -B build -DCMAKE_INSTALL_PREFIX=${PREFIX} -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_C_FLAGS="-O2 -pthread" \
        -DBUILD_SHARED_LIBS=OFF \
        -DFT_DISABLE_HARFBUZZ=ON -DFT_DISABLE_BROTLI=ON -DFT_DISABLE_BZIP2=ON \
        -DFT_DISABLE_ZLIB=ON -DFT_DISABLE_PNG=ON \
    && cmake --build build -j"$(nproc)" --target install

ARG GLU_VERSION=9.0.3
ADD https://archive.mesa3d.org/glu/glu-${GLU_VERSION}.tar.xz glu.tar.xz
RUN echo "bd43fe12f374b1192eb15fe20e45ff456b9bc26ab57f0eee919f96ca0f8a330f  glu.tar.xz" | sha256sum -c - \
    && tar -xJf glu.tar.xz && rm glu.tar.xz \
    && build-glu.sh

ARG VERSION=11.1.0
ENV VERSION=${VERSION}
ADD https://ftp.gnu.org/gnu/octave/octave-${VERSION}.tar.xz octave.tar.xz
RUN echo "8b3e2d0ec1809e8a2bed11de779014b6eb6a469c0caad1b339d29a6126e3cb6a  octave.tar.xz" | sha256sum -c - \
    && tar -xJf octave.tar.xz && rm octave.tar.xz

WORKDIR /src/octave-${VERSION}
COPY js ./js

ENV OCTAVE_LDFLAGS="\
    -L${PREFIX}/lib \
    -fexceptions \
    -s ASSERTIONS=1 \
    --post-js ./js/post.js \
    -s WASM_BIGINT=1 \
    -s ALLOW_MEMORY_GROWTH=1 \
    -s INITIAL_MEMORY=134217728 \
    -s STACK_SIZE=8388608 \
    -s EXIT_RUNTIME=1 \
    -s FORCE_FILESYSTEM=1 \
    -s ERROR_ON_UNDEFINED_SYMBOLS=0 \
    -Wl,--allow-multiple-definition \
    -s EXPORTED_RUNTIME_METHODS=callMain,FS,NODEFS,WORKERFS,ENV \
    -s INCOMING_MODULE_JS_API=arguments,noInitialRun,noFSInit,wasmBinary,locateFile,preRun,postRun,instantiateWasm,print,printErr,onExit,onAbort \
    -s INVOKE_RUN=0 \
    -s MODULARIZE=1 \
    -s EXPORT_ES6=1 \
    -lnodefs.js -lworkerfs.js \
    -lGL -lGLU \
    -s LEGACY_GL_EMULATION=1 \
    -s GL_UNSAFE_OPTS=0 \
"

RUN sed -i '/Building shared libraries is required/d' configure \
    && ! grep -q 'Building shared libraries is required' configure

RUN sed -i 's| *#error "Please port gnulib getlocalename_l-unsafe.c.*|      return (struct string_with_storage) { "C", STORAGE_INDEFINITE };|' \
        libgnu/getlocalename_l-unsafe.c \
    && ! grep -q 'Please port gnulib getlocalename' libgnu/getlocalename_l-unsafe.c

RUN sed -i 's/#if ! defined (__WIN32__)$/#if ! defined (__WIN32__) \&\& ! defined (__EMSCRIPTEN__)/' \
        liboctave/wrappers/cxx-signal-helpers.cc \
    && grep -q '__EMSCRIPTEN__' liboctave/wrappers/cxx-signal-helpers.cc

RUN sed -i 's/.*build_qt_gui = no && test .*build_fltk_graphics = no.*then/if false; then/' configure \
    && ! grep -q 'build_qt_gui = no && test' configure

COPY octave-patches/webgl-graphics-toolkit.cc /tmp/webgl-graphics-toolkit.cc
RUN cat /tmp/webgl-graphics-toolkit.cc >> libinterp/corefcn/gl-render.cc \
    && sed -i 's|^  initialize_load_path ();|  initialize_load_path ();\n  { extern void install_webgl_graphics_toolkit (interpreter\&); install_webgl_graphics_toolkit (*this); }|' \
        libinterp/corefcn/interpreter.cc \
    && grep -q 'install_webgl_graphics_toolkit (\*this)' libinterp/corefcn/interpreter.cc

RUN export F77=emf77 \
        EMCONFIGURE_JS=0 \
        gl_cv_func_nanosleep=yes \
        gl_cv_func_usleep_works=yes \
        CPPFLAGS="-I${PREFIX}/include" \
        LDFLAGS="-L${PREFIX}/lib" \
        FLIBS="-L${PREFIX}/lib -lf2c" \
        BLAS_LIBS="-lblas -lf2c" \
        LAPACK_LIBS="-llapack" \
    && emconfigure ./configure \
        --host=wasm32-unknown-emscripten \
        --prefix=${PREFIX}/octave \
        --disable-shared --enable-static \
        --enable-fortran-calling-convention=f2c \
        --disable-readline --disable-docs --disable-java \
        --without-qt --without-fltk --without-x \
        --without-qhull --without-glpk --without-arpack --without-qrupdate \
        --without-curl --without-hdf5 --without-fftw3 --without-fftw3f \
        --without-magick --without-sndfile --without-portaudio \
        --without-amd --without-camd --without-colamd --without-ccolamd \
        --without-cholmod --without-cxsparse --without-klu --without-umfpack \
        --without-bz2 --without-fontconfig \
       || { echo "=== octave configure FAILED — config.log tail ==="; \
            tail -n 120 config.log; exit 1; }

RUN emmake make -j"$(nproc)" EXEEXT=.mjs DLDFCN_LIBS= LDFLAGS="${OCTAVE_LDFLAGS}" \
    && emmake make install EXEEXT=.mjs DLDFCN_LIBS= LDFLAGS="${OCTAVE_LDFLAGS}"

RUN mkdir -p /dist \
    && CLI="$(find . -name 'octave-cli.mjs' -o -name 'octave-cli' | head -n1)" \
    && [ -n "$CLI" ] || { echo "FATAL: octave-cli not produced"; exit 1; } \
    && BASE="${CLI%.mjs}" \
    && cp "${BASE}.mjs"  /dist/octave.mjs 2>/dev/null || cp "$BASE" /dist/octave.mjs \
    && cp "${BASE}.wasm" /dist/octave.wasm \
    && sed -i 's/octave-cli\./octave./g' /dist/octave.mjs \
    && [ "$(head -c4 /dist/octave.wasm | od -An -tx1 | tr -d ' \n')" = "0061736d" ] \
    && [ "$(stat -c%s /dist/octave.wasm)" -gt 1048576 ] \
    && tar -cf /dist/octave-runtime.tar -C ${PREFIX}/octave share libexec \
    && ls -la /dist

FROM scratch AS exportor
COPY --from=builder /dist /dist
