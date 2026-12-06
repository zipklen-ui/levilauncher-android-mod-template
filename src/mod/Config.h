#pragma once

#include <string>

// Typed config. The template's config_generator turns this struct into
// config.json + config.schema.json (the Mod Menu in Levi Launcher shows these).
// Only int / bool / std::string are used, like the template's own example.
struct ModConfig {
    int  version = 1;
    bool enabled = true;

    // "performance" | "balanced" | "quality" | "custom"
    std::string preset = "balanced";

    // Empty = auto-detect options.txt. Set a full path if auto-detect fails.
    std::string options_path = "";

    // Copy options.txt to options.txt.sodium-bak once, before the first change.
    bool backup_options = true;

    // ---- used only when preset == "custom" (Sodium "Video Settings") ----
    int  render_distance     = 10;     // chunks
    bool fancy_graphics      = false;  // Graphics Quality
    bool transparent_leaves  = false;  // Leaves Quality
    bool smooth_lighting     = true;   // Smooth Lighting
    bool fancy_skies         = false;  // Clouds / Sky
    bool vsync               = false;  // VSync
    bool view_bobbing        = true;   // View Bobbing
    int  max_framerate       = 0;      // 0 = do not touch
};
