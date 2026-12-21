#pragma once
#ifndef CATA_SRC_ACCESSIBILITY_PRISM_API_H
#define CATA_SRC_ACCESSIBILITY_PRISM_API_H

// Minimal C ABI subset of Prism, the platform-agnostic screen-reader library
// used by the macOS VoiceOver backend:
// https://github.com/ethindp/prism
//
// Prism is loaded with dlopen so that Cataclysm still starts when the library
// is not installed.  Only the declarations the narrator uses are reproduced
// here; keep them in sync with Prism's include/prism.h.  The signatures below
// match Prism v0.18.4 (MPL-2.0).

#include <cstdint>

extern "C" {

struct PrismContext;
struct PrismBackend;
struct PrismConfig;

using PrismBackendId = std::uint64_t;

// Prism's enum has an int-compatible representation.  The full set is kept
// here because prism_error_string() accepts PrismError values.
enum PrismError : int {
    PRISM_OK = 0,
    PRISM_ERROR_NOT_INITIALIZED,
    PRISM_ERROR_INVALID_PARAM,
    PRISM_ERROR_NOT_IMPLEMENTED,
    PRISM_ERROR_NO_VOICES,
    PRISM_ERROR_VOICE_NOT_FOUND,
    PRISM_ERROR_SPEAK_FAILURE,
    PRISM_ERROR_MEMORY_FAILURE,
    PRISM_ERROR_RANGE_OUT_OF_BOUNDS,
    PRISM_ERROR_INTERNAL,
    PRISM_ERROR_NOT_SPEAKING,
    PRISM_ERROR_NOT_PAUSED,
    PRISM_ERROR_ALREADY_PAUSED,
    PRISM_ERROR_INVALID_UTF8,
    PRISM_ERROR_INVALID_OPERATION,
    PRISM_ERROR_ALREADY_INITIALIZED,
    PRISM_ERROR_BACKEND_NOT_AVAILABLE,
    PRISM_ERROR_UNKNOWN,
    PRISM_ERROR_INVALID_AUDIO_FORMAT,
    PRISM_ERROR_INTERNAL_BACKEND_LIMIT_EXCEEDED,
    PRISM_ERROR_BACKEND_ENTERED_UNDEFINED_STATE,
    PRISM_ERROR_LIBRARY_LOAD_FAILED,
    PRISM_ERROR_LIBRARY_INVALID,
    PRISM_ERROR_INCOMPATIBLE_ABI,
    PRISM_ERROR_COUNT
};

// Stable backend identifiers from include/prism.h.
constexpr PrismBackendId PRISM_BACKEND_AV_SPEECH =
    UINT64_C( 0x28E3429577805C24 );
constexpr PrismBackendId PRISM_BACKEND_VOICE_OVER =
    UINT64_C( 0xCB4897961A754BCB );

using prism_init_fn = PrismContext *( * )( PrismConfig * );
using prism_shutdown_fn = void ( * )( PrismContext * );
using prism_registry_create_fn = PrismBackend *( * )( PrismContext *,
        PrismBackendId );
using prism_backend_name_fn = const char *( * )( PrismBackend * );
using prism_backend_initialize_fn = PrismError ( * )( PrismBackend * );
using prism_backend_speak_fn = PrismError ( * )( PrismBackend *, const char *,
        bool );
using prism_backend_braille_fn = PrismError ( * )( PrismBackend *,
        const char * );
using prism_backend_stop_fn = PrismError ( * )( PrismBackend * );
using prism_backend_free_fn = void ( * )( PrismBackend * );
using prism_error_string_fn = const char *( * )( PrismError );
using prism_version_string_fn = const char *( * )( void );

} // extern "C"

#endif // CATA_SRC_ACCESSIBILITY_PRISM_API_H
