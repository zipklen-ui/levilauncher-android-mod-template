// SodiumOptions - Sodium-style video profile applier for Minecraft Bedrock.
//
// Pure C++17, no dependency on the Preloader SDK, so it can be unit-tested on a
// normal PC. It patches the game's options.txt ("key:value" per line).
//
// IMPORTANT: this does NOT replace Bedrock's chunk renderer (RenderDragon).
// It only applies a performance-oriented set of the game's own video options,
// the Bedrock equivalent of Sodium's "Video Settings" page.
#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace sodium_bedrock {

// Plain settings, independent of the SDK's typed config struct.
struct VideoParams {
    int  renderDistance    = 8;      // chunks
    bool fancyGraphics     = false;  // Sodium: Graphics Quality
    bool transparentLeaves = false;  // Sodium: Leaves Quality
    bool smoothLighting    = true;   // Sodium: Smooth Lighting
    bool fancySkies        = false;  // Sodium: Clouds / Sky
    bool vsync             = false;  // Sodium: VSync
    int  maxFramerate      = 0;      // 0 = leave unchanged
    bool viewBobbing       = true;   // Sodium: View Bobbing
};

// "performance" | "balanced" | "quality". Unknown names return nullopt.
std::optional<VideoParams> presetByName(const std::string& name);

using Change = std::pair<std::string, std::string>;  // options.txt key, value

// Convert params into options.txt key/value pairs.
std::vector<Change> buildChanges(const VideoParams& p);

struct ApplyResult {
    bool                     ok = false;
    std::string              message;
    std::vector<std::string> patched;  // keys that were changed
    std::vector<std::string> missing;  // keys not present in the file (left alone)
    std::vector<std::string> unchanged;
};

// Patch only keys that already exist in the file. Keys that are missing are
// reported but never invented, so a wrong key name for a given game version
// cannot corrupt the file. Writes atomically (tmp + rename). If `backup` is
// true, copies the original to "<path>.sodium-bak" once (never overwrites it).
ApplyResult applyToFile(const std::string& path,
                        const std::vector<Change>& changes,
                        bool backup);

// Same logic on in-memory text (used by applyToFile and by the tests).
std::string patchText(const std::string& text,
                      const std::vector<Change>& changes,
                      ApplyResult& result);

// Returns `overridePath` if non-empty and existing, otherwise the first
// existing candidate. Empty string if none found.
std::string findOptionsFile(const std::string& overridePath,
                            const std::vector<std::string>& extraCandidates = {});

// Default places where Bedrock keeps options.txt on Android.
std::vector<std::string> defaultCandidates();

}  // namespace sodium_bedrock
