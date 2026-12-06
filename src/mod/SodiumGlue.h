// SodiumGlue - the only thing your mod's load()/enable() has to call.
//
//   #include "mod/SodiumGlue.h"
//   ...
//   sodium_bedrock::runProfile(mConfig, [&](const std::string& s) {
//       getSelf().getLogger().info("{}", s);   // use the template's logger
//   });
//
// Header-only, depends only on Config.h and SodiumOptions.h (no SDK types).
#pragma once

#include <functional>
#include <string>

#include "mod/Config.h"
#include "mod/SodiumOptions.h"

namespace sodium_bedrock {

inline VideoParams paramsFromConfig(const ModConfig& c, std::string& why) {
    if (c.preset != "custom") {
        if (auto p = presetByName(c.preset)) {
            if (c.max_framerate > 0) p->maxFramerate = c.max_framerate;
            return *p;
        }
        why = "unknown preset '" + c.preset + "', using custom values";
    }
    VideoParams p;
    p.renderDistance    = c.render_distance;
    p.fancyGraphics     = c.fancy_graphics;
    p.transparentLeaves = c.transparent_leaves;
    p.smoothLighting    = c.smooth_lighting;
    p.fancySkies        = c.fancy_skies;
    p.vsync             = c.vsync;
    p.viewBobbing       = c.view_bobbing;
    p.maxFramerate      = c.max_framerate;
    return p;
}

// Returns true if options.txt was found and processed without error.
inline bool runProfile(const ModConfig& c,
                       const std::function<void(const std::string&)>& log) {
    if (!c.enabled) {
        log("[sodium-bedrock] disabled in config");
        return true;
    }

    std::string why;
    VideoParams p = paramsFromConfig(c, why);
    if (!why.empty()) log("[sodium-bedrock] " + why);

    std::string path = findOptionsFile(c.options_path);
    if (path.empty()) {
        log("[sodium-bedrock] options.txt not found. Set 'options_path' in the mod config.");
        return false;
    }

    ApplyResult r = applyToFile(path, buildChanges(p), c.backup_options);
    log("[sodium-bedrock] " + path + ": " + r.message);
    for (const auto& k : r.patched) log("[sodium-bedrock]   set " + k);
    for (const auto& k : r.missing)
        log("[sodium-bedrock]   skipped (key not in this game version): " + k);
    return r.ok;
}

}  // namespace sodium_bedrock
