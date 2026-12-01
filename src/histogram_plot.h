#ifndef IC_HISTOGRAM_PLOT_H
#define IC_HISTOGRAM_PLOT_H

// Draws histograms as an SVG file: a text format that any web browser shows, so the program
// needs no graphics library.

#include "image_stats.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace ic {

struct Panel {
    std::string title;
    std::string colour;
    Histogram hist;
};

/// One panel per histogram, one above the other. A panel is PLOT_W pixels wide; when there are
/// more values than that (16-bit images) each bar adds up `group` consecutive values.
inline void plot_histograms(const std::string& path, const std::vector<Panel>& panels) {
    constexpr int PLOT_W = 1024, PLOT_H = 200, LEFT = 90, TOP = 30, PANEL_H = 270, WIDTH = LEFT + PLOT_W + 40;

    std::FILE* f = std::fopen(path.c_str(), "w");
    if (!f) throw ImageError("cannot create " + path);
    const int height = PANEL_H * static_cast<int>(panels.size());
    std::fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" font-family=\"sans-serif\" "
                    "font-size=\"13\">\n<rect width=\"100%%\" height=\"100%%\" fill=\"white\"/>\n", WIDTH, height);

    for (size_t p = 0; p < panels.size(); ++p) {
        const Histogram& h = panels[p].hist;
        const int values = static_cast<int>(h.count.size());
        const int group = (values + PLOT_W - 1) / PLOT_W;  // values per bar (rounded up)
        std::vector<uint64_t> bar(static_cast<size_t>((values + group - 1) / group), 0);
        for (int i = 0; i < values; ++i) bar[static_cast<size_t>(i / group)] += h.count[static_cast<size_t>(i)];
        const uint64_t tallest = std::max<uint64_t>(1, *std::max_element(bar.begin(), bar.end()));

        const int top = static_cast<int>(p) * PANEL_H + TOP;
        const int base = top + PLOT_H;  // y grows downwards in SVG
        const double bar_w = static_cast<double>(PLOT_W) / static_cast<double>(bar.size());

        std::fprintf(f, "<text x=\"%d\" y=\"%d\">%s", LEFT, top - 10, panels[p].title.c_str());
        if (group > 1) std::fprintf(f, " (each bar adds %d values)", group);
        std::fprintf(f, "</text>\n");

        for (size_t b = 0; b < bar.size(); ++b) {
            if (bar[b] == 0) continue;
            const double bar_h = static_cast<double>(PLOT_H) * static_cast<double>(bar[b]) / static_cast<double>(tallest);
            std::fprintf(f, "<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\" fill=\"%s\"/>\n",
                         LEFT + static_cast<double>(b) * bar_w, base - bar_h, bar_w, bar_h, panels[p].colour.c_str());
        }

        // axes, the two ends of the count axis and five marks on the value axis
        std::fprintf(f, "<path d=\"M%d %dV%dH%d\" stroke=\"black\" fill=\"none\"/>\n", LEFT, top, base, LEFT + PLOT_W);
        std::fprintf(f, "<text x=\"%d\" y=\"%d\" text-anchor=\"end\">%llu</text>\n", LEFT - 6, top + 5,
                     static_cast<unsigned long long>(tallest));
        std::fprintf(f, "<text x=\"%d\" y=\"%d\" text-anchor=\"end\">0</text>\n", LEFT - 6, base);
        for (int m = 0; m <= 4; ++m)
            std::fprintf(f, "<text x=\"%d\" y=\"%d\" text-anchor=\"middle\">%d</text>\n", LEFT + m * PLOT_W / 4,
                         base + 18, h.first + m * (values - 1) / 4);
    }
    std::fprintf(f, "</svg>\n");
    const bool ok = std::ferror(f) == 0;
    if (std::fclose(f) != 0 || !ok) throw ImageError("write error in " + path);
}

}  // namespace ic

#endif  // IC_HISTOGRAM_PLOT_H
