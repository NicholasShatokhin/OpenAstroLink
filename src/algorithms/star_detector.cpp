#include "algorithms/star_detector.h"
#include <opencv2/imgproc.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

namespace oas {
namespace {
cv::Mat grayFloat(const cv::Mat &src) {
    cv::Mat g;
    if (src.channels() == 3) cv::cvtColor(src, g, cv::COLOR_BGR2GRAY);
    else if (src.channels() == 4) cv::cvtColor(src, g, cv::COLOR_BGRA2GRAY);
    else g = src;
    cv::Mat f;
    double scale = src.depth() == CV_16U ? 1.0 / 65535.0 : src.depth() == CV_8U ? 1.0 / 255.0 : 1.0;
    g.convertTo(f, CV_32F, scale);
    return f;
}

double sampledMedian(const cv::Mat &m, bool absolute = false) {
    if (m.empty()) return 0.0;
    const int stride = std::max(1, int(std::sqrt(double(m.total()) / 65536.0)));
    std::vector<float> v;
    v.reserve(std::min<std::size_t>(m.total(), 65536));
    for (int y = 0; y < m.rows; y += stride) {
        const float *row = m.ptr<float>(y);
        for (int x = 0; x < m.cols; x += stride) v.push_back(absolute ? std::abs(row[x]) : row[x]);
    }
    if (v.empty()) return 0.0;
    const auto mid = v.begin() + v.size() / 2;
    std::nth_element(v.begin(), mid, v.end());
    return *mid;
}
}

std::vector<DetectedStar> StarDetector::detect(const cv::Mat &image) const {
    std::vector<DetectedStar> out;
    if (image.empty()) return out;

    const cv::Mat gray = grayFloat(image);
    cv::Mat smooth, background, residual;
    cv::GaussianBlur(gray, smooth, {3, 3}, 0.85, 0.85, cv::BORDER_REPLICATE);
    // A local background model is essential for high-gain planetary cameras:
    // the former global mean+std threshold interpreted shot/read noise and
    // gradients as hundreds of tiny "stars" and then silently hit maxStars.
    cv::GaussianBlur(smooth, background, {0, 0}, 6.0, 6.0, cv::BORDER_REPLICATE);
    residual = smooth - background;

    const double med = sampledMedian(residual);
    cv::Mat dev;
    cv::absdiff(residual, cv::Scalar(med), dev);
    double noise = 1.4826 * sampledMedian(dev);
    if (!std::isfinite(noise) || noise < 1.0e-7) {
        cv::Scalar mean, sd;
        cv::meanStdDev(residual, mean, sd);
        noise = std::max(1.0e-7, sd[0]);
    }
    const double threshold = med + std::max(2.0, options_.thresholdSigma) * noise;
    cv::Mat mask;
    cv::compare(residual, threshold, mask, cv::CMP_GT);

    cv::Mat labels, stats, cent;
    const int n = cv::connectedComponentsWithStats(mask, labels, stats, cent, 8, CV_32S);
    for (int i = 1; i < n; ++i) {
        const int area = stats.at<int>(i, cv::CC_STAT_AREA);
        if (area < options_.minAreaPx || area > options_.maxAreaPx) continue;
        cv::Rect r(stats.at<int>(i, cv::CC_STAT_LEFT), stats.at<int>(i, cv::CC_STAT_TOP),
                   stats.at<int>(i, cv::CC_STAT_WIDTH), stats.at<int>(i, cv::CC_STAT_HEIGHT));
        if (r.width <= 0 || r.height <= 0) continue;
        const double aspect = double(std::max(r.width, r.height)) / double(std::max(1, std::min(r.width, r.height)));
        if (aspect > options_.maxAspectRatio) continue;

        double flux = 0.0, peakResidual = 0.0, peak = 0.0, wx = 0.0, wy = 0.0;
        std::vector<std::pair<double, double>> radii;
        for (int y = r.y; y < r.y + r.height; ++y) {
            for (int x = r.x; x < r.x + r.width; ++x) {
                if (labels.at<int>(y, x) != i) continue;
                const double v = std::max(0.0, double(residual.at<float>(y, x)) - med);
                flux += v;
                peakResidual = std::max(peakResidual, v);
                peak = std::max(peak, double(smooth.at<float>(y, x)));
                wx += v * x;
                wy += v * y;
            }
        }
        if (flux <= 1e-9) continue;
        const double peakSnr = peakResidual / noise;
        const double fluxSnr = flux / (noise * std::sqrt(double(std::max(1, area))));
        if (peakSnr < options_.minPeakSnr || fluxSnr < options_.minFluxSnr) continue;

        const double cx = wx / flux, cy = wy / flux;
        for (int y = r.y; y < r.y + r.height; ++y) {
            for (int x = r.x; x < r.x + r.width; ++x) {
                if (labels.at<int>(y, x) != i) continue;
                const double v = std::max(0.0, double(residual.at<float>(y, x)) - med);
                if (v > 0.0) radii.push_back({std::hypot(x - cx, y - cy), v});
            }
        }
        std::sort(radii.begin(), radii.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
        double acc = 0.0, hfr = 0.0;
        for (const auto &[rad, v] : radii) {
            acc += v;
            if (acc >= flux * 0.5) { hfr = rad; break; }
        }
        if (!std::isfinite(hfr) || hfr < 0.20 || hfr > 64.0) continue;
        out.push_back({{cx, cy}, flux, peak, hfr});
    }

    std::sort(out.begin(), out.end(), [](const auto &a, const auto &b) { return a.flux > b.flux; });
    if (int(out.size()) > options_.maxStars) out.resize(options_.maxStars);
    return out;
}
}
