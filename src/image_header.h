#ifndef IC_IMAGE_HEADER_H
#define IC_IMAGE_HEADER_H

// The start of every compressed file (lossless and lossy): what the decoder
// needs to rebuild the image file exactly, written with the BitWriter.
//
//   magic        4 bytes, "ICL2" (lossless) or "ICY2" (lossy)
//   format       8 bits   0 = RAW, 1 = PGM, 2 = PPM
//   channels     8 bits   1 or 3
//   bpp          8 bits   8 or 16
//   big_endian   1 bit    byte order of 16-bit RAW files
//   maxval      16 bits
//   rows, cols  16 bits each (stored minus 1, so 65536 fits)
//   header      32-bit length + bytes   original PGM/PPM header, comments included
//   trailer     32-bit length + bytes   bytes after the pixels (normally none)
//
// Helpers to read a whole file into memory and to write bytes to a file are here too.

#include "bit_stream.h"
#include "image_io.h"

#include <cstdio>
#include <string>
#include <vector>

namespace ic {

inline void write_string(BitWriter& w, const std::string& s) {
    w.write_bits(static_cast<uint32_t>(s.size()), 32);
    for (unsigned char ch : s) w.write_bits(ch, 8);
}

inline std::string read_string(BitReader& r) {
    const uint32_t n = r.read_bits(32);
    std::string s;
    for (uint32_t i = 0; i < n; ++i) s.push_back(static_cast<char>(r.read_bits(8)));
    return s;
}

inline void write_image_header(BitWriter& w, const char magic[4], const Image& img) {
    for (int i = 0; i < 4; ++i) w.write_bits(static_cast<unsigned char>(magic[i]), 8);
    w.write_bits(static_cast<uint32_t>(img.format), 8);
    w.write_bits(static_cast<uint32_t>(img.channels), 8);
    w.write_bits(static_cast<uint32_t>(img.bpp), 8);
    w.write_bit(img.big_endian ? 1 : 0);
    w.write_bits(img.maxval, 16);
    w.write_bits(static_cast<uint32_t>(img.rows - 1), 16);
    w.write_bits(static_cast<uint32_t>(img.cols - 1), 16);
    write_string(w, img.header);
    write_string(w, img.trailer);
}

/// Reads the header; the returned image has no pixels yet.
inline Image read_image_header(BitReader& r, const char magic[4]) {
    for (int i = 0; i < 4; ++i)
        if (r.read_bits(8) != static_cast<unsigned char>(magic[i]))
            throw CodecError("not a file of this codec (wrong magic)");
    Image img;
    const uint32_t format = r.read_bits(8);
    img.channels = static_cast<int>(r.read_bits(8));
    img.bpp = static_cast<int>(r.read_bits(8));
    img.big_endian = r.read_bit() == 1;
    img.maxval = r.read_bits(16);
    img.rows = static_cast<int>(r.read_bits(16)) + 1;
    img.cols = static_cast<int>(r.read_bits(16)) + 1;
    if (format > 2 || (img.channels != 1 && img.channels != 3) || (img.bpp != 8 && img.bpp != 16))
        throw CodecError("corrupt file header");
    img.format = static_cast<ImgFormat>(format);
    img.header = read_string(r);
    img.trailer = read_string(r);
    return img;
}

inline std::vector<uint8_t> read_file(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) throw CodecError("cannot open " + path);
    std::vector<uint8_t> data;
    unsigned char buf[1 << 16];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) data.insert(data.end(), buf, buf + n);
    std::fclose(f);
    return data;
}

inline void write_file(const std::string& path, const std::vector<uint8_t>& data) {
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) throw CodecError("cannot create " + path);
    const bool ok = std::fwrite(data.data(), 1, data.size(), f) == data.size();
    if (std::fclose(f) != 0 || !ok) throw CodecError("write error in " + path);
}

}  // namespace ic

#endif  // IC_IMAGE_HEADER_H
