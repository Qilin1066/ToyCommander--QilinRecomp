#include "gdrom.hpp"
#include <filesystem>
#include <fstream>
#include <cstdio>
int main(int argc, char** argv) {
    namespace fs=std::filesystem;
    if (argc!=2) return 2;
    const auto root=fs::absolute(argv[1]).lexically_normal();
    if (root.parent_path()!=fs::current_path() || !root.filename().string().starts_with("cue-time-")) return 2;
    fs::create_directories(root);
    struct Cleanup { fs::path root; ~Cleanup(){std::error_code ec;fs::remove_all(root,ec);} } cleanup{root};
    for (const char* name:{"one.bin","two.bin","three.bin"}) {std::ofstream file(root/name,std::ios::binary);file.seekp(2351);file.put(0);}
    const auto cue=[&](const char* time) {
        std::ofstream file(root/"disc.cue");
        file << "REM SINGLE-DENSITY AREA\nFILE \"one.bin\" BINARY\nTRACK 01 MODE1/2352\nINDEX 01 00:00:00\n"
                "FILE \"two.bin\" BINARY\nTRACK 02 AUDIO\nINDEX 01 " << time <<
                "\nREM HIGH-DENSITY AREA\nFILE \"three.bin\" BINARY\nTRACK 03 MODE1/2352\nINDEX 01 00:00:00\n";
    };
    cue("00:00:00"); if (!qilin::gdrom::Disc::open(root/"disc.cue")) return 2;
    cue("1073741824:00:00");
    if (qilin::gdrom::Disc::open(root/"disc.cue")) {
        std::fprintf(stderr,"overflowing CUE time wrapped into a valid track offset\n");return 1;
    }
    return 0;
}
