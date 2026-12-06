// clang++ -std=c++17 -Isrc tests/test_glue.cpp src/mod/SodiumOptions.cpp -o t2 && ./t2
#include <cassert>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#include "mod/SodiumGlue.h"

int main() {
    const std::string path = "/tmp/sodium_glue_test.txt";
    std::remove((path + ".sodium-bak").c_str());
    { std::ofstream f(path); f << "gfx_viewdistance:32\ngfx_fancygraphics:1\n"; }

    ModConfig c;
    c.preset = "performance";
    c.options_path = path;
    std::vector<std::string> logs;
    bool ok = sodium_bedrock::runProfile(c, [&](const std::string& s) { logs.push_back(s); });
    assert(ok);
    std::ifstream in(path); std::stringstream ss; ss << in.rdbuf();
    assert(ss.str() == "gfx_viewdistance:6\ngfx_fancygraphics:0\n");

    // disabled -> file untouched
    { std::ofstream f(path); f << "gfx_viewdistance:32\n"; }
    c.enabled = false;
    assert(sodium_bedrock::runProfile(c, [](const std::string&) {}));
    std::ifstream in2(path); std::stringstream s2; s2 << in2.rdbuf();
    assert(s2.str() == "gfx_viewdistance:32\n");

    // unknown preset falls back to custom values
    c.enabled = true; c.preset = "weird"; c.render_distance = 4;
    assert(sodium_bedrock::runProfile(c, [](const std::string&) {}));
    std::ifstream in3(path); std::stringstream s3; s3 << in3.rdbuf();
    assert(s3.str() == "gfx_viewdistance:4\n");

    // no options file
    c.options_path = "/tmp/nope/options.txt";
    std::cout << "GLUE TESTS PASSED\n";
}
