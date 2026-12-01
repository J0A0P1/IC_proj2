// img_lossy_enc -- lossy image encoder (Part III, item 6)
//
//   img_lossy_enc [-q quality] [-v] input_img compressed_file                          (PGM, PPM)
//   img_lossy_enc [-q quality] -rows R -cols C [-bpp 16 [-be|-le]] input_img compressed_file   (RAW)
//
// quality: integer 1..100 (default 75); higher quality = smaller error, larger file.

#include "image_header.h"
#include "image_io.h"
#include "lossy_codec.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

void usage(std::FILE* f) {
    std::fprintf(f,
                 "usage: img_lossy_enc [-q quality] [-v] [-rows R -cols C [-bpp 8|16] [-be|-le]] input_img compressed_file\n"
                 "  -q N   quality 1..100 (default 75)\n"
                 "  -v     print size, bits per pixel and time\n");
}

}  // namespace

int main(int argc, char** argv) {
    ic::RawParams raw;
    try {
        raw = ic::parse_raw_flags(argc, argv);
    } catch (const ic::ImageError& e) {
        std::fprintf(stderr, "img_lossy_enc: %s\n", e.what());
        return 2;
    }
    int quality = 75;
    bool verbose = false;
    int i = 1;
    for (; i < argc && argv[i][0] == '-'; ++i) {
        const std::string a = argv[i];
        if (a == "-h") { usage(stdout); return 0; }
        if (a == "-v") { verbose = true; continue; }
        if (a == "-q" && i + 1 < argc) {
            char* end = nullptr;
            const long q = std::strtol(argv[++i], &end, 10);
            if (*end == '\0' && q >= 1 && q <= 100) { quality = static_cast<int>(q); continue; }
        }
        usage(stderr);
        return 2;
    }
    if (argc - i != 2) { usage(stderr); return 2; }

    try {
        const auto t0 = std::chrono::steady_clock::now();
        const ic::Image img = ic::read_image(argv[i], raw);
        const std::vector<uint8_t> data = ic::lossy_encode(img, quality);
        ic::write_file(argv[i + 1], data);
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        if (verbose)
            std::fprintf(stderr, "%s: q=%d, %zu bytes, %.4f bpp, %.3f s\n", argv[i], quality, data.size(),
                         8.0 * static_cast<double>(data.size()) / (static_cast<double>(img.rows) * img.cols), s);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "img_lossy_enc: %s\n", e.what());
        return 1;
    }
    return 0;
}
