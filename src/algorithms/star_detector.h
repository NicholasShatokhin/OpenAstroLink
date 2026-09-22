#pragma once
#include "core/astro_types.h"

namespace oas {
struct StarDetectorOptions {
    double thresholdSigma{4.0};
    int minAreaPx{2};
    int maxAreaPx{300};
    int maxStars{100};
    double minPeakSnr{5.0};
    double minFluxSnr{7.0};
    double maxAspectRatio{4.5};
};
class StarDetector {
public:
    explicit StarDetector(StarDetectorOptions options = {}) : options_(options) {}
    std::vector<DetectedStar> detect(const cv::Mat &image) const;
private:
    StarDetectorOptions options_;
};
}
