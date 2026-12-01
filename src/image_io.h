#ifndef IC_IMAGE_IO_H
#define IC_IMAGE_IO_H

// Reading and writing RAW, PGM (P5) and PPM (P6) images, 8 or 16 bits per
// sample, into one in-memory model shared by every program of the project.
//
//   RAW   no header; rows, cols, bpp (8|16) and, for 16 bpp, the byte order
//         come from the command line (-rows -cols -bpp -be|-le)
//   PGM   "P5" width height maxval, one channel; maxval > 255 means 16 bpp
//   PPM   "P6" width height maxval, three channels (R,G,B interleaved)
//         16-bit PGM/PPM samples are big-endian (netpbm specification)
//
// The PGM/PPM header (comments included) and any bytes after the pixel data
// are kept verbatim, so write_image(read_image(f)) gives back f byte for byte.

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace ic {

/// A file that is not a valid image of the expected kind, or cannot be read/written.
class ImageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

enum class ImgFormat : uint8_t { RAW = 0, PGM = 1, PPM = 2 };

struct RawParams {
    int rows = 0, cols = 0, bpp = 8;
    bool big_endian = true;
};

struct Image {
    ImgFormat format = ImgFormat::PGM;
    int rows = 0, cols = 0, channels = 1, bpp = 8;
    uint32_t maxval = 255;
    bool big_endian = true;      // RAW 16 bpp only (PGM/PPM 16 bpp are always big-endian)
    std::string header;          // PGM/PPM header bytes exactly as in the file (empty for RAW)
    std::string trailer;         // bytes after the pixel data, kept verbatim (normally empty)
    std::vector<uint16_t> px;    // samples, row-major, channels interleaved (R,G,B)

    uint16_t& at(int r, int c, int ch = 0) { return px[(static_cast<size_t>(r) * cols + c) * channels + ch]; }
    uint16_t at(int r, int c, int ch = 0) const { return px[(static_cast<size_t>(r) * cols + c) * channels + ch]; }
    size_t samples() const { return static_cast<size_t>(rows) * cols * channels; }
};

namespace detail {

inline std::string read_all(const std::string& path) {
    std::FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) throw ImageError("cannot open " + path);
    std::string data;
    char buf[1 << 16];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) data.append(buf, n);
    const bool err = std::ferror(f) != 0;
    std::fclose(f);
    if (err) throw ImageError("read error in " + path);
    return data;
}

inline std::string extension(const std::string& path) {
    const auto dot = path.find_last_of('.');
    std::string ext = dot == std::string::npos ? "" : path.substr(dot + 1);
    for (char& ch : ext) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return ext;
}

// skips whitespace and '#' comments of a netpbm header
inline size_t skip_space(const std::string& d, size_t i) {
    while (i < d.size()) {
        if (d[i] == '#') {
            while (i < d.size() && d[i] != '\n' && d[i] != '\r') ++i;
        } else if (std::isspace(static_cast<unsigned char>(d[i]))) {
            ++i;
        } else {
            break;
        }
    }
    return i;
}

inline uint32_t read_number(const std::string& d, size_t& i, const std::string& path) {
    i = skip_space(d, i);
    if (i >= d.size() || !std::isdigit(static_cast<unsigned char>(d[i]))) throw ImageError("bad netpbm header in " + path);
    uint64_t v = 0;
    while (i < d.size() && std::isdigit(static_cast<unsigned char>(d[i]))) {
        v = v * 10 + static_cast<uint64_t>(d[i++] - '0');
        if (v > 0xFFFFFFFFu) throw ImageError("bad netpbm header in " + path);
    }
    return static_cast<uint32_t>(v);
}

inline void unpack(Image& img, const std::string& d, size_t off) {
    const size_t n = img.samples();
    img.px.resize(n);
    const auto* p = reinterpret_cast<const uint8_t*>(d.data()) + off;
    if (img.bpp == 8) {
        for (size_t i = 0; i < n; ++i) img.px[i] = p[i];
    } else if (img.big_endian) {
        for (size_t i = 0; i < n; ++i) img.px[i] = static_cast<uint16_t>(p[2 * i] << 8 | p[2 * i + 1]);
    } else {
        for (size_t i = 0; i < n; ++i) img.px[i] = static_cast<uint16_t>(p[2 * i + 1] << 8 | p[2 * i]);
    }
}

}  // namespace detail

/// Format from the extension: .raw .pgm .ppm (any case). Throws ImageError otherwise.
inline ImgFormat format_of(const std::string& path) {
    const std::string ext = detail::extension(path);
    if (ext == "raw") return ImgFormat::RAW;
    if (ext == "pgm") return ImgFormat::PGM;
    if (ext == "ppm") return ImgFormat::PPM;
    throw ImageError("unknown image extension (use .raw, .pgm or .ppm): " + path);
}

inline Image read_image(const std::string& path, const RawParams& raw) {
    const std::string d = detail::read_all(path);
    Image img;
    img.format = format_of(path);
    size_t off = 0;
    if (img.format == ImgFormat::RAW) {
        if (raw.rows <= 0 || raw.cols <= 0 || (raw.bpp != 8 && raw.bpp != 16))
            throw ImageError("RAW images need -rows, -cols and -bpp 8|16");
        img.rows = raw.rows;
        img.cols = raw.cols;
        img.bpp = raw.bpp;
        img.big_endian = raw.big_endian;
        img.maxval = (1u << img.bpp) - 1;
    } else {
        const char want = img.format == ImgFormat::PGM ? '5' : '6';
        if (d.size() < 2 || d[0] != 'P' || d[1] != want)
            throw ImageError(path + ": expected a binary " + (want == '5' ? "PGM (P5)" : "PPM (P6)") + " file");
        size_t i = 2;
        const uint32_t w = detail::read_number(d, i, path);
        const uint32_t h = detail::read_number(d, i, path);
        img.maxval = detail::read_number(d, i, path);
        if (i >= d.size() || !std::isspace(static_cast<unsigned char>(d[i])) || w == 0 || h == 0 || w > 1u << 16
            || h > 1u << 16 || img.maxval == 0 || img.maxval > 65535)
            throw ImageError("bad netpbm header in " + path);
        off = i + 1;  // exactly one whitespace byte before the data
        img.cols = static_cast<int>(w);
        img.rows = static_cast<int>(h);
        img.channels = img.format == ImgFormat::PPM ? 3 : 1;
        img.bpp = img.maxval > 255 ? 16 : 8;
        img.big_endian = true;
        img.header = d.substr(0, off);
    }
    const size_t bytes = img.samples() * static_cast<size_t>(img.bpp / 8);
    if (d.size() - off < bytes) throw ImageError(path + ": the file is shorter than the image size says");
    if (img.format == ImgFormat::RAW && d.size() != bytes) throw ImageError(path + ": file size does not match -rows -cols -bpp");
    detail::unpack(img, d, off);
    img.trailer = d.substr(off + bytes);
    return img;
}

inline void write_image(const std::string& path, const Image& img) {
    std::string out = img.header;
    const size_t n = img.samples();
    out.reserve(out.size() + n * static_cast<size_t>(img.bpp / 8) + img.trailer.size());
    if (img.bpp == 8) {
        for (size_t i = 0; i < n; ++i) out.push_back(static_cast<char>(img.px[i]));
    } else {
        for (size_t i = 0; i < n; ++i) {
            const auto hi = static_cast<char>(img.px[i] >> 8), lo = static_cast<char>(img.px[i] & 0xFF);
            if (img.big_endian) { out.push_back(hi); out.push_back(lo); }
            else { out.push_back(lo); out.push_back(hi); }
        }
    }
    out += img.trailer;
    std::FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) throw ImageError("cannot create " + path);
    const bool ok = std::fwrite(out.data(), 1, out.size(), f) == out.size();
    if (std::fclose(f) != 0 || !ok) throw ImageError("write error in " + path);
}

/// Parses and removes -rows N -cols N -bpp N -be -le from argv (argc is updated).
/// Throws ImageError on a malformed value.
inline RawParams parse_raw_flags(int& argc, char** argv) {
    RawParams p;
    int out = 1;
    auto value = [&](int& i) -> int {
        if (i + 1 >= argc) throw ImageError(std::string(argv[i]) + " needs a value");
        char* end = nullptr;
        const long v = std::strtol(argv[++i], &end, 10);
        if (*end != '\0' || v <= 0 || v > 1 << 16) throw ImageError(std::string("bad value for ") + argv[i - 1]);
        return static_cast<int>(v);
    };
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "-rows") p.rows = value(i);
        else if (a == "-cols") p.cols = value(i);
        else if (a == "-bpp") p.bpp = value(i);
        else if (a == "-be") p.big_endian = true;
        else if (a == "-le") p.big_endian = false;
        else argv[out++] = argv[i];
    }
    argc = out;
    argv[argc] = nullptr;
    return p;
}

}  // namespace ic

#endif  // IC_IMAGE_IO_H
