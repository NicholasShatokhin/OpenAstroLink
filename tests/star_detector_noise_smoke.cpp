#include "algorithms/star_detector.h"

#include <QCoreApplication>
#include <opencv2/imgproc.hpp>
#include <iostream>
#include <random>
#include <vector>
#include <algorithm>

namespace {
cv::Mat noisySparseField(double blurSigma = 0.0) {
    constexpr int w = 960, h = 540;
    cv::Mat f(h, w, CV_32F, cv::Scalar(0.010f));
    std::mt19937 rng(0x0A57A0u);
    std::normal_distribution<float> noise(0.0f, 0.0022f);
    for (int y = 0; y < h; ++y) {
        auto *row = f.ptr<float>(y);
        for (int x = 0; x < w; ++x) row[x] = std::max(0.0f, row[x] + noise(rng));
    }
    const cv::Point stars[] = {{160,120},{470,245},{785,395},{690,95}};
    const float peaks[] = {0.32f,0.44f,0.27f,0.36f};
    for (int i = 0; i < 4; ++i) {
        cv::Mat impulse = cv::Mat::zeros(h, w, CV_32F);
        impulse.at<float>(stars[i]) = peaks[i];
        cv::GaussianBlur(impulse, impulse, cv::Size(), 1.35, 1.35, cv::BORDER_REPLICATE);
        f += impulse;
    }
    // Isolated hot pixels must not turn a sparse field into maxStars=100.
    f.at<float>(40, 40) = 0.95f;
    f.at<float>(500, 900) = 0.85f;
    if (blurSigma > 0.0) cv::GaussianBlur(f, f, cv::Size(), blurSigma, blurSigma, cv::BORDER_REPLICATE);
    cv::min(f, 1.0, f);
    cv::Mat out; f.convertTo(out, CV_16U, 65535.0);
    return out;
}

double medianHfr(std::vector<oas::DetectedStar> stars) {
    std::vector<double> h;
    for (const auto &s : stars) if (s.hfrPx > 0.0) h.push_back(s.hfrPx);
    if (h.empty()) return 0.0;
    auto m = h.begin() + h.size()/2;
    std::nth_element(h.begin(), m, h.end());
    return *m;
}
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    oas::StarDetector detector;
    const auto sharp = detector.detect(noisySparseField());
    const auto blurred = detector.detect(noisySparseField(1.8));
    if (sharp.size() < 3 || sharp.size() > 12) {
        std::cerr << "sparse high-gain field produced implausible star count: " << sharp.size() << "\n";
        return 1;
    }
    if (sharp.size() == 100) {
        std::cerr << "historical maxStars=100 noise saturation reproduced\n";
        return 2;
    }
    const double hSharp = medianHfr(sharp), hBlur = medianHfr(blurred);
    if (!(hSharp > 0.0 && hBlur > hSharp)) {
        std::cerr << "HFR did not grow with defocus: sharp=" << hSharp << " blur=" << hBlur << "\n";
        return 3;
    }
    std::cout << "star detector noise smoke PASS: sharpStars=" << sharp.size()
              << " sharpHFR=" << hSharp << " blurredHFR=" << hBlur << "\n";
    return 0;
}
