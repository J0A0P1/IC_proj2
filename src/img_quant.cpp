// img_quant -- uniform scalar quantization of an image (Part I, item 2)
//
//   img_quant -b bits input_img output_img                                       (PGM, PPM)
//   img_quant -b bits -rows R -cols C [-bpp 16 [-be|-le]] input_img output_img   (RAW)
//
// The output has the same format, size and bpp as the input; each sample (each channel) takes
// one of at most 2^bits values.

#include "image_io.h"
#include "quantizer.h"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace {

void usage(std::FILE* f) {
    std::fprintf(f,
                 "usage: img_quant -b bits [-rows R -cols C [-bpp 8|16] [-be|-le]] input_img output_img\n"
                 "  -b bits   bits per sample to keep: 1 to the bpp of the input\n"
                 "  the output has the same format as the input (.pgm, .ppm or .raw)\n");
}

}  // namespace

int main(int argc, char** argv) {
    ic::RawParams raw;
    try {
        raw = ic::parse_raw_flags(argc, argv);
    } catch (const ic::ImageError& e) {
        std::fprintf(stderr, "img_quant: %s\n", e.what());
        return 2;
    }
    int bits = 0;
    int i = 1;
    for (; i < argc && argv[i][0] == '-'; ++i) {
        const std::string a = argv[i];
        if (a == "-h") { usage(stdout); return 0; }
        if (a == "-b" && i + 1 < argc) {
            char* end = nullptr;
            const long v = std::strtol(argv[++i], &end, 10);
            if (*end != '\0' || v < 1 || v > 16) {
                std::fprintf(stderr, "img_quant: -b needs an integer from 1 to 16\n");
                return 2;
            }
            bits = static_cast<int>(v);
        } else {
            usage(stderr);
            return 2;
        }
    }
    if (bits == 0 || argc - i != 2) { usage(stderr); return 2; }

    try {
        ic::Image img = ic::read_image(argv[i], raw);
        if (ic::format_of(argv[i + 1]) != img.format) {
            std::fprintf(stderr, "img_quant: the output must have the same format as the input\n");
            return 2;
        }
        ic::uniform_quantize(img, bits);
        ic::write_image(argv[i + 1], img);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "img_quant: %s\n", e.what());
        return 1;
    }
    return 0;
}
