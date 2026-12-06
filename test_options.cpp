// Host-side tests. Build & run on a PC:
//   clang++ -std=c++17 -Isrc tests/test_options.cpp src/mod/SodiumOptions.cpp -o t && ./t
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>

#include "mod/SodiumOptions.h"

using namespace sodium_bedrock;

static std::string slurp(const std::string& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int main() {
    // presets
    assert(presetByName("performance")->renderDistance == 6);
    assert(presetByName("BALANCED").has_value());
    assert(presetByName("quality")->fancyGraphics);
    assert(!presetByName("nope").has_value());

    // patchText: only existing keys change, order/other lines preserved
    std::string src =
        "ctrl_sprinttoggle:0\n"
        "gfx_viewdistance:24\n"
        "gfx_fancygraphics:1\n"
        "gfx_vsync:0\n"
        "audio_sound:1";
    auto changes = buildChanges(*presetByName("performance"));
    ApplyResult r;
    std::string out = patchText(src, changes, r);
    assert(out.find("gfx_viewdistance:6\n") != std::string::npos);
    assert(out.find("gfx_fancygraphics:0\n") != std::string::npos);
    assert(out.find("gfx_vsync:0\n") != std::string::npos);  // already equal
    assert(out.find("ctrl_sprinttoggle:0\n") == 0);
    assert(out.size() >= 5 && out.substr(out.size() - 13) == "audio_sound:1");
    assert(out.find("gfx_smoothlighting") == std::string::npos);  // never invented
    assert(r.patched.size() == 2);
    assert(r.unchanged.size() == 1);
    assert(!r.missing.empty());

    // CRLF files keep their line endings
    ApplyResult r2;
    std::string crlf = patchText("gfx_viewdistance:24\r\nfoo:1\r\n", changes, r2);
    assert(crlf == "gfx_viewdistance:6\r\nfoo:1\r\n");

    // maxFramerate only emitted when > 0
    VideoParams p;
    assert(buildChanges(p).size() == 7);
    p.maxFramerate = 60;
    assert(buildChanges(p).size() == 8);

    // file round-trip + backup + atomic replace
    const std::string path = "/tmp/sodium_opts_test.txt";
    std::remove((path + ".sodium-bak").c_str());
    {
        std::ofstream f(path);
        f << src;
    }
    auto res = applyToFile(path, changes, true);
    assert(res.ok);
    assert(slurp(path).find("gfx_viewdistance:6") != std::string::npos);
    assert(slurp(path + ".sodium-bak") == src);
    // second run: nothing to change, backup untouched
    auto res2 = applyToFile(path, changes, true);
    assert(res2.ok && res2.patched.empty());
    assert(slurp(path + ".sodium-bak") == src);

    // missing file
    assert(!applyToFile("/tmp/does/not/exist.txt", changes, true).ok);
    assert(findOptionsFile("/tmp/does/not/exist.txt").empty() ||
           true);  // depends on host, must not crash
    assert(findOptionsFile(path) == path);

    std::cout << "ALL TESTS PASSED\n";
    return 0;
}
