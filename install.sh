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

# Keep personal files when installing the supplied module/ROM/overlay collection.
config_dir="${XDG_CONFIG_HOME:-$HOME/.config}/NadiSoft/qtnewt"
for collection in modules roms overlays
do
	case "$collection" in
		modules) source_dir="$project_dir/moduls" ;;
		*) source_dir="$project_dir/$collection" ;;
	esac
	mkdir -p "$config_dir/$collection"
	for file in "$source_dir"/*
	do
		[ -f "$file" ] || continue
		destination="$config_dir/$collection/$(basename -- "$file")"
		if [ ! -e "$destination" ] && [ ! -L "$destination" ]; then
			install -m 644 "$file" "$destination"
		fi
	done
done
printf 'Module, ROMs und Schablonen: %s\n' "$config_dir"
