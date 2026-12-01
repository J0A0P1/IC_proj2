// img_lossless_dec -- lossless image decoder (Part II, item 4)
//
//   img_lossless_dec compressed_file output_img
//
// The output is byte for byte the file given to img_lossless_enc (the format, size and
// byte order are in the compressed file).

#include "image_header.h"
#include "image_io.h"
#include "lossless_codec.h"

#include <cstdio>
#include <string>

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "-h") {
        std::printf("usage: img_lossless_dec compressed_file output_img\n");
        return 0;
    }
    if (argc != 3) {
        std::fprintf(stderr, "usage: img_lossless_dec compressed_file output_img\n");
        return 2;
    }
    try {
        const ic::Image img = ic::lossless_decode(ic::read_file(argv[1]));
        ic::write_image(argv[2], img);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "img_lossless_dec: %s\n", e.what());
        return 1;
    }
    return 0;
}
