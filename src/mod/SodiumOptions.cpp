#include "mod/SodiumOptions.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <sys/stat.h>

namespace sodium_bedrock {

namespace {

bool fileExists(const std::string& p) {
    struct stat st {};
    return !p.empty() && ::stat(p.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

bool readAll(const std::string& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}

bool writeAll(const std::string& p, const std::string& data) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(data.data(), static_cast<std::streamsize>(data.size()));
    out.flush();
    return static_cast<bool>(out);
}

std::string boolStr(bool b) { return b ? "1" : "0"; }

}  // namespace

std::optional<VideoParams> presetByName(const std::string& rawName) {
    std::string name = rawName;
    std::transform(name.begin(), name.end(), name.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });

    VideoParams p;
    if (name == "performance") {
        p.renderDistance    = 6;
        p.fancyGraphics     = false;
        p.transparentLeaves = false;
        p.smoothLighting    = false;
        p.fancySkies        = false;
        p.vsync             = false;
        p.viewBobbing       = false;
        return p;
    }
    if (name == "balanced") {
        p.renderDistance    = 10;
        p.fancyGraphics     = false;
        p.transparentLeaves = false;
        p.smoothLighting    = true;
        p.fancySkies        = false;
        p.vsync             = false;
        p.viewBobbing       = true;
        return p;
    }
    if (name == "quality") {
        p.renderDistance    = 16;
        p.fancyGraphics     = true;
        p.transparentLeaves = true;
        p.smoothLighting    = true;
        p.fancySkies        = true;
        p.vsync             = true;
        p.viewBobbing       = true;
        return p;
    }
    return std::nullopt;
}

// NOTE: key names are the ones Bedrock has used in options.txt in past
// versions. They are verified at runtime: keys missing from the file are
// skipped (see ApplyResult::missing), never created.
std::vector<Change> buildChanges(const VideoParams& p) {
    std::vector<Change> c;
    c.emplace_back("gfx_viewdistance", std::to_string(std::max(2, p.renderDistance)));
    c.emplace_back("gfx_fancygraphics", boolStr(p.fancyGraphics));
    c.emplace_back("gfx_transparentleaves", boolStr(p.transparentLeaves));
    c.emplace_back("gfx_smoothlighting", boolStr(p.smoothLighting));
    c.emplace_back("gfx_fancyskies", boolStr(p.fancySkies));
    c.emplace_back("gfx_vsync", boolStr(p.vsync));
    c.emplace_back("gfx_viewbobbing", boolStr(p.viewBobbing));
    if (p.maxFramerate > 0) {
        c.emplace_back("gfx_max_framerate", std::to_string(p.maxFramerate));
    }
    return c;
}

std::string patchText(const std::string& text,
                      const std::vector<Change>& changes,
                      ApplyResult& r) {
    std::vector<bool> seen(changes.size(), false);

    std::string out;
    out.reserve(text.size() + 16);

    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find('\n', pos);
        bool   hasNl = nl != std::string::npos;
        std::string line = text.substr(pos, hasNl ? nl - pos : std::string::npos);

        // keep a trailing '\r' (Windows line endings) out of the value
        std::string cr;
        if (!line.empty() && line.back() == '\r') {
            cr = "\r";
            line.pop_back();
        }

        size_t colon = line.find(':');
        if (colon != std::string::npos) {
            std::string key = line.substr(0, colon);
            for (size_t i = 0; i < changes.size(); ++i) {
                if (changes[i].first == key) {
                    seen[i] = true;
                    std::string oldVal = line.substr(colon + 1);
                    if (oldVal == changes[i].second) {
                        r.unchanged.push_back(key);
                    } else {
                        line = key + ":" + changes[i].second;
                        r.patched.push_back(key);
                    }
                    break;
                }
            }
        }

        out += line;
        out += cr;
        if (hasNl) out += '\n';

        if (!hasNl) break;
        pos = nl + 1;
    }

    for (size_t i = 0; i < changes.size(); ++i) {
        if (!seen[i]) r.missing.push_back(changes[i].first);
    }
    return out;
}

ApplyResult applyToFile(const std::string& path,
                        const std::vector<Change>& changes,
                        bool backup) {
    ApplyResult r;
    std::string text;
    if (!readAll(path, text)) {
        r.message = "cannot read " + path;
        return r;
    }

    std::string patched = patchText(text, changes, r);

    if (r.patched.empty()) {
        r.ok = true;
        r.message = "nothing to change";
        return r;
    }

    if (backup) {
        std::string bak = path + ".sodium-bak";
        if (!fileExists(bak) && !writeAll(bak, text)) {
            r.ok = false;
            r.message = "cannot write backup " + bak + " (options.txt left untouched)";
            return r;
        }
    }

    std::string tmp = path + ".sodium-tmp";
    if (!writeAll(tmp, patched)) {
        r.ok = false;
        r.message = "cannot write " + tmp;
        return r;
    }
    if (std::rename(tmp.c_str(), path.c_str()) != 0) {
        std::remove(tmp.c_str());
        r.ok = false;
        r.message = "cannot replace " + path;
        return r;
    }

    r.ok = true;
    r.message = "patched " + std::to_string(r.patched.size()) + " option(s)";
    return r;
}

std::vector<std::string> defaultCandidates() {
    const char* tail = "/games/com.mojang/minecraftpe/options.txt";
    std::vector<std::string> v;
    for (const char* base : {
             "/storage/emulated/0/Android/data/com.mojang.minecraftpe/files",
             "/sdcard/Android/data/com.mojang.minecraftpe/files",
             "/data/data/com.mojang.minecraftpe/files",
             "/data/user/0/com.mojang.minecraftpe/files",
         }) {
        v.push_back(std::string(base) + tail);
    }
    return v;
}

std::string findOptionsFile(const std::string& overridePath,
                            const std::vector<std::string>& extra) {
    if (fileExists(overridePath)) return overridePath;
    for (const auto& c : extra)
        if (fileExists(c)) return c;
    for (const auto& c : defaultCandidates())
        if (fileExists(c)) return c;
    return {};
}

}  // namespace sodium_bedrock
