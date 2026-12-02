#!/usr/bin/env bash
# Fetch the pinned Prism macOS release used by the VoiceOver/AVSpeech backend.
# The caller supplies the destination dylib path; Prism's NOTICE and license are
# written beside it so an app bundle can redistribute the library.
#
# Usage: fetch-prism-macos.sh <path/to/libprism.dylib>

set -euo pipefail

OUTPUT="${1:?output dylib path required}"
DESTINATION="$(dirname "$OUTPUT")"

PRISM_VERSION="0.18.4"
PRISM_ARCHIVE="prism-macos-universal.zip"
PRISM_URL="https://github.com/ethindp/prism/releases/download/v${PRISM_VERSION}/${PRISM_ARCHIVE}"
PRISM_SHA256="838195f8e671b85fcea5c7239e27dd15a30e2cac1e320df4288e16a3c49391be"

TMPDIR_PRISM="$(mktemp -d "${TMPDIR:-/tmp}/cataclysm-prism.XXXXXX")"
trap 'rm -rf "$TMPDIR_PRISM"' EXIT

echo "Downloading Prism ${PRISM_VERSION} for macOS"
curl --fail --location --retry 3 --output "$TMPDIR_PRISM/$PRISM_ARCHIVE" "$PRISM_URL"

if command -v shasum >/dev/null 2>&1; then
    printf '%s  %s\n' "$PRISM_SHA256" "$TMPDIR_PRISM/$PRISM_ARCHIVE" | shasum -a 256 -c -
else
    printf '%s  %s\n' "$PRISM_SHA256" "$TMPDIR_PRISM/$PRISM_ARCHIVE" | sha256sum -c -
fi

unzip -q "$TMPDIR_PRISM/$PRISM_ARCHIVE" \
    "dynamic/release/lib/libprism.dylib" \
    "NOTICE" \
    "LICENSES/prism/mpl-2.0.txt" \
    -d "$TMPDIR_PRISM/unpacked"

mkdir -p "$DESTINATION"
install -m 0644 "$TMPDIR_PRISM/unpacked/dynamic/release/lib/libprism.dylib" "$OUTPUT.tmp"
mv -f "$OUTPUT.tmp" "$OUTPUT"
install -m 0644 "$TMPDIR_PRISM/unpacked/NOTICE" "$DESTINATION/PRISM-NOTICE.txt"
install -m 0644 "$TMPDIR_PRISM/unpacked/LICENSES/prism/mpl-2.0.txt" \
    "$DESTINATION/PRISM-LICENSE.txt"

echo "Prism ${PRISM_VERSION} ready at $OUTPUT"
