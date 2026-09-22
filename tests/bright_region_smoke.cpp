#include "algorithms/bright_region_detector.h"

#include <QColor>
#include <QImage>
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace oas;

static void require(bool condition, const char *message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    {
        QImage image(320, 240, QImage::Format_Grayscale8);
        image.fill(24);
        for (int y = 110; y < 175; ++y) {
            uchar *row = image.scanLine(y);
            for (int x = 215; x < 285; ++x) row[x] = 245;
        }
        const auto r = detectBrightRegion(image);
        require(r.valid, "bright rectangle must be detected");
        require(r.centerPx.x() > 210.0 && r.centerPx.x() < 290.0,
                "detector x coordinate must land on bright rectangle, not first tile");
        require(r.centerPx.y() > 105.0 && r.centerPx.y() < 180.0,
                "detector y coordinate must land on bright rectangle, not first tile");
        require(r.contrast > 100.0, "bright rectangle should have strong local contrast");
        require(!(std::abs(r.centerPx.x() - 4.0) < 0.1 && std::abs(r.centerPx.y() - 4.0) < 0.1),
                "regression: x=4,y=4 unsigned-best bug returned first block");
    }

    {
        QImage flat(320, 240, QImage::Format_Grayscale8);
        flat.fill(96);
        const auto r = detectBrightRegion(flat);
        require(!r.valid, "uniform frame must not invent a bright target");
    }

    {
        QImage large(1600, 1200, QImage::Format_Grayscale8);
        large.fill(15);
        for (int y = 760; y < 980; ++y) {
            uchar *row = large.scanLine(y);
            for (int x = 1180; x < 1460; ++x) row[x] = 250;
        }
        const auto r = detectBrightRegion(large);
        require(r.valid, "large-frame bright region must be detected after internal downscale");
        require(r.centerPx.x() > 1150.0 && r.centerPx.x() < 1490.0,
                "large-frame x coordinate must map back to source pixels");
        require(r.centerPx.y() > 730.0 && r.centerPx.y() < 1010.0,
                "large-frame y coordinate must map back to source pixels");
    }

    std::cout << "BRIGHT_REGION_SMOKE_PASS\n";
    return 0;
}
