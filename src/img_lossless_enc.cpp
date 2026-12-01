// img_lossless_enc -- lossless image encoder (Part II, item 4)
//
//   img_lossless_enc [flags] input_img compressed_file                      (PGM, PPM)
//   img_lossless_enc [flags] -rows R -cols C input_img compressed_file      (RAW 8 bpp)
//   img_lossless_enc [flags] -rows R -cols C -bpp 16 [-be|-le] input_img compressed_file
//
// flags: -p N (predictor: 0 = MED, 1..7 = lossless JPEG; default: best of the 8), -c N (PPM colour: 0 = RGB,
//        1 = YCoCg-R), -noctx (one Golomb k per plane), -v (print size, bpp and time)

#include "image_header.h"
#include "image_io.h"
#include "lossless_codec.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

void usage(std::FILE* f) {
    std::fprintf(f,
                 "usage: img_lossless_enc [flags] [-rows R -cols C [-bpp 8|16] [-be|-le]] input_img compressed_file\n"
                 "  input: .pgm, .ppm or .raw (RAW needs -rows and -cols; 16 bpp RAW is -be by default)\n"
                 "  -p N     predictor: 0 MED of JPEG-LS, 1..7 lossless JPEG predictors\n"
                 "           (default: try the 8 and keep the smallest file; -p N is 8x faster)\n"
                 "  -c N     PPM colour: 0 RGB, 1 YCoCg-R (default)\n"
                 "  -noctx   one Golomb parameter per plane (no activity context)\n"
                 "  -v       print size, bits per pixel and time\n");
}

// parses an integer in [lo, hi]; -1 if it is not one
int number(const char* s, int lo, int hi) {
    char* end = nullptr;
    const long v = std::strtol(s, &end, 10);
    return (*end == '\0' && v >= lo && v <= hi) ? static_cast<int>(v) : -1;
}

}  // namespace

int main(int argc, char** argv) {
    ic::RawParams raw;
    try {
        raw = ic::parse_raw_flags(argc, argv);
    } catch (const ic::ImageError& e) {
        std::fprintf(stderr, "img_lossless_enc: %s\n", e.what());
        return 2;
    }
    ic::LosslessOptions opt;
    bool verbose = false;
    int i = 1;
    for (; i < argc && argv[i][0] == '-'; ++i) {
        const std::string a = argv[i];
        if (a == "-h") { usage(stdout); return 0; }
        if (a == "-noctx") opt.use_context = false;
        else if (a == "-v") verbose = true;
        else if (a == "-p" && i + 1 < argc && (opt.predictor = number(argv[++i], 0, 7)) >= 0) {}
        else if (a == "-c" && i + 1 < argc && (opt.color = number(argv[++i], 0, 1)) >= 0) {}
        else { usage(stderr); return 2; }
    }
    if (argc - i != 2) { usage(stderr); return 2; }

    try {
        const auto t0 = std::chrono::steady_clock::now();
        const ic::Image img = ic::read_image(argv[i], raw);
        const std::vector<uint8_t> data = ic::lossless_encode(img, opt);
        ic::write_file(argv[i + 1], data);
        const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        if (verbose)
            std::fprintf(stderr, "%s: %zu bytes, %.4f bpp, %.3f s\n", argv[i], data.size(),
                         8.0 * static_cast<double>(data.size()) / (static_cast<double>(img.rows) * img.cols), s);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "img_lossless_enc: %s\n", e.what());
        return 1;
    }
    return 0;
}
