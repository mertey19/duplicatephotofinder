#include "ImageHash.h"

#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>

#include <algorithm>
#include <bitset>
#include <vector>

namespace {

// Convert any input image to a single-channel 8-bit grayscale matrix.
cv::Mat toGray(const cv::Mat& image)
{
    if (image.empty())
        return cv::Mat();

    cv::Mat gray;
    switch (image.channels()) {
    case 1:
        gray = image;
        break;
    case 3:
        cv::cvtColor(image, gray, cv::COLOR_BGR2GRAY);
        break;
    case 4:
        cv::cvtColor(image, gray, cv::COLOR_BGRA2GRAY);
        break;
    default:
        image.convertTo(gray, CV_8U);
        break;
    }
    return gray;
}

} // namespace

namespace ImageHash {

uint64_t averageHash(const cv::Mat& image)
{
    cv::Mat gray = toGray(image);
    if (gray.empty())
        return 0;

    cv::Mat small;
    cv::resize(gray, small, cv::Size(8, 8), 0, 0, cv::INTER_AREA);

    const double mean = cv::mean(small)[0];

    uint64_t hash = 0;
    int bit = 0;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c, ++bit) {
            if (small.at<uchar>(r, c) >= mean)
                hash |= (uint64_t(1) << bit);
        }
    }
    return hash;
}

uint64_t differenceHash(const cv::Mat& image)
{
    cv::Mat gray = toGray(image);
    if (gray.empty())
        return 0;

    // 9 columns produce 8 horizontal comparisons per row -> 8 x 8 = 64 bits.
    cv::Mat small;
    cv::resize(gray, small, cv::Size(9, 8), 0, 0, cv::INTER_AREA);

    uint64_t hash = 0;
    int bit = 0;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c, ++bit) {
            if (small.at<uchar>(r, c) > small.at<uchar>(r, c + 1))
                hash |= (uint64_t(1) << bit);
        }
    }
    return hash;
}

uint64_t perceptualHash(const cv::Mat& image)
{
    cv::Mat gray = toGray(image);
    if (gray.empty())
        return 0;

    // 1) Downscale to 32x32 and move to float for the DCT.
    cv::Mat small;
    cv::resize(gray, small, cv::Size(32, 32), 0, 0, cv::INTER_AREA);

    cv::Mat floatImg;
    small.convertTo(floatImg, CV_32F);

    // 2) Discrete Cosine Transform; the low frequencies (top-left) capture the
    //    overall structure of the image.
    cv::Mat dctMat;
    cv::dct(floatImg, dctMat);

    // 3) Keep the top-left 8x8 block of low-frequency coefficients.
    cv::Mat block = dctMat(cv::Rect(0, 0, 8, 8)).clone();

    // 4) Median of the block, excluding the DC term (0,0) which dominates and
    //    would skew the threshold.
    std::vector<float> coeffs;
    coeffs.reserve(63);
    for (int r = 0; r < 8; ++r)
        for (int c = 0; c < 8; ++c)
            if (!(r == 0 && c == 0))
                coeffs.push_back(block.at<float>(r, c));

    std::nth_element(coeffs.begin(), coeffs.begin() + coeffs.size() / 2, coeffs.end());
    const float median = coeffs[coeffs.size() / 2];

    // 5) Each coefficient becomes one bit: 1 if above the median.
    uint64_t hash = 0;
    int bit = 0;
    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c, ++bit) {
            if (block.at<float>(r, c) > median)
                hash |= (uint64_t(1) << bit);
        }
    }
    return hash;
}

int hammingDistance(uint64_t a, uint64_t b)
{
    return static_cast<int>(std::bitset<64>(a ^ b).count());
}

} // namespace ImageHash
