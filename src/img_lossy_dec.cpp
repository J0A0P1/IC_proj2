// img_lossy_dec -- lossy image decoder (Part III, item 6)
//
//   img_lossy_dec compressed_file output_img
//
// The output has the format, size and header of the original image.

#include "image_header.h"
#include "image_io.h"
#include "lossy_codec.h"

#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "-h") {
        std::printf("usage: img_lossy_dec compressed_file output_img\n");
        return 0;
    }
    if (argc != 3) {
        std::fprintf(stderr, "usage: img_lossy_dec compressed_file output_img\n");
        return 2;
    }
    try {
        ic::write_image(argv[2], ic::lossy_decode(ic::read_file(argv[1])));
    } catch (const std::exception& e) {
        std::fprintf(stderr, "img_lossy_dec: %s\n", e.what());
        return 1;
    }
    return 0;
}
