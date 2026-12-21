#include "accessibility_prism.h"

#if defined(__APPLE__)

#include "accessibility.h"
#include "accessibility_prism_api.h"

#include <dlfcn.h>
#include <mach-o/dyld.h>

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "debug.h"

namespace
{

constexpr const char *prism_library_name = "libprism.dylib";

std::string executable_directory()
{
    std::uint32_t size = 0;
    _NSGetExecutablePath( nullptr, &size );
    if( size == 0 ) {
        return std::string();
    }

    std::string path( size, '\0' );
    if( _NSGetExecutablePath( path.data(), &size ) != 0 ) {
        return std::string();
    }
    path.resize( std::strlen( path.c_str() ) );

    std::error_code error;
    const std::filesystem::path resolved = std::filesystem::weakly_canonical( path, error );
    if( error ) {
        return std::filesystem::path( path ).parent_path().string();
    }
    return resolved.parent_path().string();
}

std::vector<std::string> prism_library_candidates()
{
    std::vector<std::string> candidates;

    // This override is useful for development builds and for packaging tools
    // that keep Prism outside the application bundle.
    if( const char *override_path = std::getenv( "CATA_PRISM_LIBRARY" ) ) {
        if( override_path[0] != '\0' ) {
            candidates.emplace_back( override_path );
        }
    }

    const std::string directory = executable_directory();
    if( !directory.empty() ) {
        const std::filesystem::path executable_path( directory );
        // The macOS app target copies the game into Contents/Resources.
        candidates.push_back( ( executable_path / prism_library_name ).string() );
        // Also accept the two usual bundle locations used by macOS packaging.
        candidates.push_back( ( executable_path / ".." / "Frameworks" / prism_library_name ).string() );
        candidates.push_back( ( executable_path / ".." / "Resources" / prism_library_name ).string() );
    }

    // Common package-manager locations, then the normal dyld search path.
    candidates.emplace_back( "/opt/homebrew/lib/libprism.dylib" );
    candidates.emplace_back( "/usr/local/lib/libprism.dylib" );
    candidates.emplace_back( prism_library_name );

    return candidates;
}

struct prism_api {
    void *library = nullptr;
    std::string loaded_path;

    prism_init_fn init = nullptr;
    prism_shutdown_fn shutdown = nullptr;
    prism_registry_create_fn create_backend = nullptr;
    prism_backend_name_fn backend_name = nullptr;
    prism_backend_initialize_fn initialize_backend = nullptr;
    prism_backend_speak_fn speak = nullptr;
    prism_backend_braille_fn braille = nullptr;
    prism_backend_stop_fn stop = nullptr;
    prism_backend_free_fn free_backend = nullptr;
    prism_error_string_fn error_string = nullptr;
    prism_version_string_fn version_string = nullptr;

    template<typename function_type>
    bool resolve( function_type &function, const char *name )
    {
        function = reinterpret_cast<function_type>( dlsym( library, name ) );
        return function != nullptr;
    }

    bool load()
    {
        for( const std::string &candidate : prism_library_candidates() ) {
            library = dlopen( candidate.c_str(), RTLD_NOW | RTLD_LOCAL );
            if( library != nullptr ) {
                loaded_path = candidate;
                break;
            }
        }

        if( library == nullptr ) {
            DebugLog( D_INFO, DC_ALL ) << "Prism could not be loaded; accessibility narration is unavailable.";
            return false;
        }

        const bool resolved =
            resolve( init, "prism_init" ) &&
            resolve( shutdown, "prism_shutdown" ) &&
            resolve( create_backend, "prism_registry_create" ) &&
            resolve( backend_name, "prism_backend_name" ) &&
            resolve( initialize_backend, "prism_backend_initialize" ) &&
            resolve( speak, "prism_backend_speak" ) &&
            resolve( braille, "prism_backend_braille" ) &&
            resolve( stop, "prism_backend_stop" ) &&
            resolve( free_backend, "prism_backend_free" ) &&
            resolve( error_string, "prism_error_string" ) &&
            resolve( version_string, "prism_version_string" );

        if( !resolved ) {
            DebugLog( D_INFO, DC_ALL ) << "Prism at " << loaded_path
                                       << " does not expose the expected C API.";
            dlclose( library );
            library = nullptr;
            return false;
        }

        DebugLog( D_INFO, DC_ALL ) << "Loaded Prism " << version_string() << " from "
                                   << loaded_path << '.';
        return true;
    }
};

class prism_voiceover_backend final : public speech_backend
{
    public:
        ~prism_voiceover_backend() override
        {
            if( backend_handle != nullptr ) {
                api.free_backend( backend_handle );
            }
            if( context != nullptr ) {
                api.shutdown( context );
            }
        }

        prism_voiceover_backend() = default;
        prism_voiceover_backend( const prism_voiceover_backend & ) = delete;
        prism_voiceover_backend &operator=( const prism_voiceover_backend & ) = delete;

        bool initialize()
        {
            if( !api.load() ) {
                return false;
            }

            context = api.init( nullptr );
            if( context == nullptr ) {
                DebugLog( D_INFO, DC_ALL ) << "Prism failed to create a context.";
                return false;
            }

            // Prefer VoiceOver so screen-reader users get the system reader's
            // own speech settings and braille support.  If VoiceOver is not
            // running, fall back to AVSpeechSynthesizer through Prism.
            if( try_backend( PRISM_BACKEND_VOICE_OVER, "VoiceOver" ) ) {
                return true;
            }

            DebugLog( D_INFO, DC_ALL )
                    << "VoiceOver is unavailable; falling back to AVSpeechSynthesizer.";
            if( try_backend( PRISM_BACKEND_AV_SPEECH, "AVSpeechSynthesizer" ) ) {
                return true;
            }

            api.shutdown( context );
            context = nullptr;
            return false;
        }

        void speak( const narration_request &request ) override
        {
            const PrismError error = api.speak( backend_handle, request.text.c_str(),
                                                request.interrupt );
            if( error != PRISM_OK ) {
                DebugLog( D_INFO, DC_ALL ) << "Prism speech failed: " << api.error_string( error );
            }
        }

        void cancel() override
        {
            const PrismError error = api.stop( backend_handle );
            // VoiceOver's announcement path cannot cancel posted utterances.
            if( error != PRISM_OK && error != PRISM_ERROR_NOT_IMPLEMENTED ) {
                DebugLog( D_INFO, DC_ALL ) << "Prism stop failed: " << api.error_string( error );
            }
        }

        void braille( const std::string &text ) override
        {
            const PrismError error = api.braille( backend_handle, text.c_str() );
            if( error != PRISM_OK && error != PRISM_ERROR_NOT_IMPLEMENTED ) {
                DebugLog( D_INFO, DC_ALL ) << "Prism braille failed: " << api.error_string( error );
            }
        }

    private:
        bool try_backend( PrismBackendId id, const char *description )
        {
            backend_handle = api.create_backend( context, id );
            if( backend_handle == nullptr ) {
                DebugLog( D_INFO, DC_ALL ) << "Prism has no " << description
                                           << " backend in this build.";
                return false;
            }

            const PrismError error = api.initialize_backend( backend_handle );
            if( error != PRISM_OK ) {
                DebugLog( D_INFO, DC_ALL ) << "Prism could not initialize " << description
                                           << ": " << api.error_string( error );
                api.free_backend( backend_handle );
                backend_handle = nullptr;
                return false;
            }

            DebugLog( D_INFO, DC_ALL ) << "Prism backend " << api.backend_name( backend_handle )
                                       << " is ready.";
            return true;
        }

        prism_api api;
        PrismContext *context = nullptr;
        PrismBackend *backend_handle = nullptr;
};

std::unique_ptr<prism_voiceover_backend> &active_prism_backend()
{
    static std::unique_ptr<prism_voiceover_backend> backend;
    return backend;
}

} // namespace

bool initialize_prism_accessibility()
{
    get_narration_service().set_backend( nullptr );
    active_prism_backend().reset();

    auto backend = std::make_unique<prism_voiceover_backend>();
    if( !backend->initialize() ) {
        return false;
    }

    get_narration_service().set_backend( backend.get() );
    active_prism_backend() = std::move( backend );
    return true;
}

void shutdown_prism_accessibility()
{
    get_narration_service().set_backend( nullptr );
    active_prism_backend().reset();
}

#endif // __APPLE__
