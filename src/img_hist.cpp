// img_hist -- histograms and entropies of an image (Part I, item 1)
//
//   img_hist [-bits lo-hi] [-o plot.svg] input_img                                      (PGM, PPM)
//   img_hist [-bits lo-hi] [-o plot.svg] -rows R -cols C [-bpp 16 [-be|-le]] input_img  (RAW)

#include "histogram_plot.h"
#include "image_io.h"
#include "image_stats.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

namespace {

void usage(std::FILE* f) {
    std::fprintf(f,
                 "usage: img_hist [-bits lo-hi] [-o plot.svg] [-rows R -cols C [-bpp 8|16] [-be|-le]] input_img\n"
                 "  input: .pgm, .ppm or .raw (RAW needs -rows and -cols; 16 bpp RAW is -be by default)\n"
                 "  -bits lo-hi   use only bits lo..hi of each sample, 0 = least significant (e.g. 0-5)\n"
                 "  -o file.svg   histogram plot (default: <input name>_hist.svg in the current folder)\n"
                 "prints the first-order entropy of the pixel values and of the horizontal and vertical\n"
                 "differences between neighbouring pixels, per channel\n");
}

}  // namespace

int main(int argc, char** argv) {
    ic::RawParams raw;
    try {
        raw = ic::parse_raw_flags(argc, argv);
    } catch (const ic::ImageError& e) {
        std::fprintf(stderr, "img_hist: %s\n", e.what());
        return 2;
    }
    int lo = -1, hi = -1;  // -1: all the bits
    std::string plot;
    int i = 1;
    for (; i < argc && argv[i][0] == '-'; ++i) {
        const std::string a = argv[i];
        if (a == "-h") { usage(stdout); return 0; }
        if (a == "-bits" && i + 1 < argc) {
            const std::string r = argv[++i];
            int used = 0;  // sscanf stores here how many characters it read
            if (std::sscanf(r.c_str(), "%d-%d%n", &lo, &hi, &used) != 2 || used != static_cast<int>(r.size())
                || lo < 0 || hi < lo || hi > 15) {
                std::fprintf(stderr, "img_hist: bad bit range '%s'\n", r.c_str());
                return 2;
            }
        } else if (a == "-o" && i + 1 < argc) {
            plot = argv[++i];
        } else {
            usage(stderr);
            return 2;
        }
    }
    if (argc - i != 1) { usage(stderr); return 2; }

    try {
        const std::string input = argv[i];
        const ic::Image img = ic::read_image(input, raw);
        const bool all_bits = lo < 0;
        if (all_bits) { lo = 0; hi = img.bpp - 1; }
        if (hi >= img.bpp) {
            std::fprintf(stderr, "img_hist: the image has %d bits per sample (0-%d)\n", img.bpp, img.bpp - 1);
            return 2;
        }
        if (plot.empty()) plot = std::filesystem::path(input).stem().string() + "_hist.svg";
        std::error_code ec;
        if (std::filesystem::equivalent(plot, input, ec)) {
            std::fprintf(stderr, "img_hist: the plot cannot overwrite the input image\n");
            return 2;
        }

        std::printf("%s: %d rows x %d cols, %d channel(s), %d bpp, bits %d-%d\n", input.c_str(), img.rows, img.cols,
                    img.channels, img.bpp, lo, hi);
        std::printf("first-order entropy (bits per symbol)\n");
        std::printf("%-7s %9s %9s %9s\n", "channel", "values", "h_diff", "v_diff");

        const char* names[] = {"R", "G", "B"};
        const char* colours[] = {"#c62828", "#2e7d32", "#1565c0"};
        std::vector<ic::Panel> panels;
        for (int ch = 0; ch < img.channels; ++ch) {
            const bool rgb = img.channels == 3;
            const std::vector<int> v = ic::channel_values(img, ch, lo, hi);
            // end of the value axis: the largest value the selected bits can hold; for whole
            // samples, the maxval of the file (e.g. 4095 in a 12-bit PGM)
            int top = (1 << (hi - lo + 1)) - 1;
            if (all_bits) top = std::max(static_cast<int>(img.maxval), *std::max_element(v.begin(), v.end()));

            const ic::Histogram values = ic::value_histogram(v, top);
            std::printf("%-7s %9.4f %9.4f %9.4f\n", rgb ? names[ch] : "gray", ic::entropy(values),
                        ic::entropy(ic::horizontal_histogram(v, img.rows, img.cols, top)),
                        ic::entropy(ic::vertical_histogram(v, img.rows, img.cols, top)));

            std::string title = rgb ? std::string("channel ") + names[ch] : "gray";
            title += ", bits " + std::to_string(lo) + "-" + std::to_string(hi);
            panels.push_back({title, rgb ? colours[ch] : "#424242", values});
        }
        ic::plot_histograms(plot, panels);
        std::printf("histogram plot: %s\n", plot.c_str());
    } catch (const std::exception& e) {
        std::fprintf(stderr, "img_hist: %s\n", e.what());
        return 1;
    }
    return 0;
}
