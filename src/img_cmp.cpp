// img_cmp -- maximum absolute error and PSNR of an image against its original (Part I, item 3)
//
//   img_cmp original_img other_img                                       (PGM, PPM)
//   img_cmp -rows R -cols C [-bpp 16 [-be|-le]] original_img other_img   (RAW)

#include "image_io.h"
#include "metrics.h"

#include <cstdio>
#include <string>

namespace {

void usage(std::FILE* f) {
    std::fprintf(f,
                 "usage: img_cmp [-rows R -cols C [-bpp 8|16] [-be|-le]] original_img other_img\n"
                 "  both images: same size, channels and maximum value (the RAW flags apply to both)\n"
                 "prints the maximum absolute error and the PSNR (peak = maximum value of the original);\n"
                 "PPM images get one line per channel and the line 'all' for the three together\n");
}

void print_line(const char* name, const ic::Error& e, uint32_t peak) {
    std::printf("%-7s %13u %11.4f\n", name, e.max_abs, ic::psnr_from_mse(e.mse, peak));  // "inf" when equal
}

}  // namespace

int main(int argc, char** argv) {
    ic::RawParams raw;
    try {
        raw = ic::parse_raw_flags(argc, argv);
    } catch (const ic::ImageError& e) {
        std::fprintf(stderr, "img_cmp: %s\n", e.what());
        return 2;
    }
    if (argc == 2 && std::string(argv[1]) == "-h") { usage(stdout); return 0; }
    if (argc != 3 || argv[1][0] == '-') { usage(stderr); return 2; }

    try {
        const ic::Image original = ic::read_image(argv[1], raw);
        const ic::Image other = ic::read_image(argv[2], raw);
        ic::check_comparable(original, other);
        std::printf("%-7s %13s %11s\n", "channel", "max_abs_error", "psnr_db");
        if (original.channels == 3) {
            const char* names[] = {"R", "G", "B"};
            for (int ch = 0; ch < 3; ++ch)
                print_line(names[ch], ic::channel_error(original, other, ch), original.maxval);
        }
        print_line("all", ic::channel_error(original, other), original.maxval);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "img_cmp: %s\n", e.what());
        return 1;
    }
    return 0;
}
