#pragma once

#include <QImage>
#include <QPointF>

namespace oas {

struct BrightRegionResult {
    bool valid{false};
    QPointF centerPx{};
    double localMean{0.0};
    double globalMean{0.0};
    double contrast{0.0};
    int blockSizePx{0};
};

// Locate the brightest *area* in an image rather than a single hot/saturated
// pixel.  Coordinates are always returned in the original image pixel frame,
// even when the detector downsamples internally for bounded preview cost.
BrightRegionResult detectBrightRegion(const QImage &input);

} // namespace oas
