#!/usr/bin/env bash

set -e

BUILD_DIR="build"
BUILD_TYPE="Debug"

# Optional first flag: --release  → use build-release (CMAKE_BUILD_TYPE=Release)
if [ "${1:-}" = "--release" ]; then
    BUILD_DIR="build-release"
    BUILD_TYPE="Release"
    shift
fi

if [ ! -f "$BUILD_DIR/CMakeCache.txt" ]; then
    echo "Configuring $BUILD_DIR ($BUILD_TYPE)..."
    cmake -B "$BUILD_DIR" -G Ninja -DCMAKE_BUILD_TYPE="$BUILD_TYPE"
fi

# No target args: build everything in the selected tree
if [ "$#" -eq 0 ]; then
    cmake --build "$BUILD_DIR" --target \
        ModularSynth_AU \
        ModularSynth_VST3 \
        ModularSynth_Standalone
    exit 0
fi

BUILD_TARGETS=()

for arg in "$@"; do
    case "$arg" in
    au)
        BUILD_TARGETS+=("ModularSynth_AU")
        ;;
    vst3)
        BUILD_TARGETS+=("ModularSynth_VST3")
        ;;
    standalone)
        BUILD_TARGETS+=("ModularSynth_Standalone")
        ;;
    *)
        echo "Error: Unknown target '$arg'"
        echo "Usage: ./buildall.sh [--release] [au|vst3|standalone]..."
        exit 1
        ;;
    esac
done

cmake --build "$BUILD_DIR" --target "${BUILD_TARGETS[@]}"
