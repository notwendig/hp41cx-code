#!/bin/sh
set -eu

project_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
build_dir="$project_dir/build-release"

# Additional arguments are passed to CMake, for example -DCMAKE_PREFIX_PATH=...
cmake -S "$project_dir" -B "$build_dir" \
	-DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_INSTALL_PREFIX="$HOME/.local" \
	-DCMAKE_INSTALL_LIBDIR=lib "$@"
cmake --build "$build_dir" --parallel 4
cmake --install "$build_dir"
