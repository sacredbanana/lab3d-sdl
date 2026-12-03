# Base image with cross-building support
FROM --platform=$BUILDPLATFORM tonistiigi/xx AS xx

# Builder stage with Ubuntu and required tools. Anything newer than Mantic (23.10) gets conflicting signed-by GPG issues.
# Use oldest supported LTS release (currently 22.04). This ensures maximum compatibility.
FROM --platform=$BUILDPLATFORM ubuntu:22.04 AS builder

# Copy xx scripts to the build stage
COPY --from=xx / /

# Prepare apt and install basic tools
RUN apt-get update && apt-get install -y clang lld cmake patchelf wget

# Export TARGETPLATFORM and other necessary ARGs
ARG TARGETPLATFORM

# Set up environment for cross-building
# Update and install dependencies with architecture considerations
RUN xx-apt-get install -y libstdc++-11-dev libglu1-mesa libglu1-mesa-dev libsdl2-2.0-0 libsdl2-image-2.0-0 libsdl2-image-dev

# Download and build the latest version of SDL2. This version doesn't link directly to any
# external libraries (except low-level ones like libc, libdl, etc). Instead, it loads them
# at runtime.
#
# This lets us package a lot fewer dependencies.
#

WORKDIR /deps/sdl-build

RUN wget https://github.com/libsdl-org/SDL/archive/refs/tags/release-2.32.10.tar.gz -O sdl-source.tar.gz && \
  tar zxvf sdl-source.tar.gz && \
  mv SDL-release-* sdl-source

RUN mkdir build && \
  cmake -S sdl-source -B build $(xx-clang --print-cmake-defines) -DCMAKE_INSTALL_PREFIX=/deps && \
  cmake --build build --parallel && \
  make -C build install

WORKDIR /work

FROM builder AS builder2

# Copy the source files
COPY . .

# Uncomment to debug .dockerignore - list files in work dir
# RUN find > file-list.txt

# Configure and build the project
RUN rm -rf build && mkdir build && cd build && \
    cmake $(xx-clang --print-cmake-defines) -DCMAKE_PREFIX_PATH=/deps .. && \
    make && \
    make install

# After make install (around line 29):
# Create .deb package
RUN cd build && \
    cpack -G DEB && \
    ls -la *.deb || echo "No .deb files created"

# Prepare the final stage
RUN cd /work && \
    mv dist/linux ken

# Copy library dependencies
RUN python3 tools/appimage/copy_deps.py /work/ken/ken --cc xx-clang -L /deps/lib --dest /work/ken/lib

# Patch RPATH on main binary and all dependencies
RUN patchelf --set-rpath '$ORIGIN/lib' /work/ken/ken && \
    patchelf --set-rpath '$ORIGIN' /work/ken/lib/*

# Package the application
RUN tar -czf kens-labyrinth-$(xx-info os)-$(xx-info arch)$(xx-info variant).tar.gz -C ken . && \
    mv *.tar.gz ken/ && \
    if [ -f build/*.deb ]; then \
        cp build/*.deb ken/kens-labyrinth-$(xx-info os)-$(xx-info arch)$(xx-info variant).deb; \
    fi

# RUN mv file-list.txt ken/

# Minimal final image
FROM scratch AS ken
COPY --from=builder2 /work/ken /
ENTRYPOINT ["/"]
