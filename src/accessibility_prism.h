#pragma once
#ifndef CATA_SRC_ACCESSIBILITY_PRISM_H
#define CATA_SRC_ACCESSIBILITY_PRISM_H

#if defined(__APPLE__)

/// Start the Prism-backed narrator.  VoiceOver is preferred, with
/// AVSpeechSynthesizer as the fallback.  Returns false and leaves the narration
/// service without a backend when Prism cannot initialize either one; the game
/// must continue to run in that case.
bool initialize_prism_accessibility();

/// Release the Prism context and backend.  The Prism library itself remains
/// loaded until process exit, matching the NVDA backend's shutdown behavior.
void shutdown_prism_accessibility();

#endif // __APPLE__

#endif // CATA_SRC_ACCESSIBILITY_PRISM_H
