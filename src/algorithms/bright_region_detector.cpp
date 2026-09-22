#include "algorithms/bright_region_detector.h"

#include <algorithm>

namespace oas {

BrightRegionResult detectBrightRegion(const QImage &input) {
    BrightRegionResult out;
    if (input.isNull()) return out;

    QImage gray = input.convertToFormat(QImage::Format_Grayscale8);
    const int sourceWidth = gray.width();
    const int sourceHeight = gray.height();
    if (sourceWidth <= 0 || sourceHeight <= 0) return out;

    if (std::max(gray.width(), gray.height()) > 800) {
        gray = gray.scaled(800, 800, Qt::KeepAspectRatio, Qt::FastTransformation);
    }

    const int block = std::clamp(std::min(gray.width(), gray.height()) / 32, 8, 32);
    const int step = std::max(4, block / 2);
    out.blockSizePx = block;

    double total = 0.0;
    quint64 count = 0;
    for (int y = 0; y < gray.height(); ++y) {
        const uchar *row = gray.constScanLine(y);
        for (int x = 0; x < gray.width(); ++x) {
            total += row[x];
            ++count;
        }
    }
    if (count == 0) return out;
    out.globalMean = total / double(count);

    // This must remain floating point.  A previous declaration grouped `best`
    // with an unsigned counter (`quint64 count=0,best=-1`), which converted -1
    // to UINT64_MAX.  No tile could then beat it, so the detector always
    // reported the first block center (typically x=4,y=4 at 320x240/bin2).
    double bestMean = -1.0;
    int bestX = 0;
    int bestY = 0;

    for (int y = 0; y + block <= gray.height(); y += step) {
        for (int x = 0; x + block <= gray.width(); x += step) {
            double sum = 0.0;
            for (int yy = 0; yy < block; ++yy) {
                const uchar *row = gray.constScanLine(y + yy);
                for (int xx = 0; xx < block; ++xx) sum += row[x + xx];
            }
            const double mean = sum / double(block * block);
            if (mean > bestMean) {
                bestMean = mean;
                bestX = x;
                bestY = y;
            }
        }
    }

    if (bestMean < 0.0) return out;
    out.localMean = bestMean;
    out.contrast = bestMean - out.globalMean;

    // Reject nearly uniform frames instead of inventing a target from noise.
    if (out.contrast < 2.0) return out;

    const double scaleX = double(sourceWidth) / double(gray.width());
    const double scaleY = double(sourceHeight) / double(gray.height());
    out.centerPx = QPointF((bestX + 0.5 * block) * scaleX,
                           (bestY + 0.5 * block) * scaleY);
    out.valid = true;
    return out;
}

} // namespace oas
