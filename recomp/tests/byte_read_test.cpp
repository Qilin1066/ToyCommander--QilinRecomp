#include "gdrom.hpp"
#include <cstdio>
#include <exception>
#include <limits>
int main() {
    qilin::gdrom::Disc disc;
    const auto empty = disc.read(0,0);
    if (!empty || !empty->empty()) return 1;
    const uint64_t max = std::numeric_limits<uint64_t>::max();
    for (uint64_t bytes : {max,max-1023,max-2046,max-2047}) {
        try {
            if (disc.read(0,bytes)) return 1;
        } catch (const std::exception& e) {
            std::fprintf(stderr,"oversized byte count escaped range checking: %s\n",e.what());
            return 1;
        }
    }
    return 0;
}
