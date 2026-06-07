#pragma once

#include <cstdint>

namespace cv { class Mat; }

// ---------------------------------------------------------------------------
// ImageHash
// ---------------------------------------------------------------------------
// Perceptual image hashing helpers built on top of OpenCV core/imgproc.
//
// A perceptual hash condenses the *visual content* of an image into a compact
// 64-bit fingerprint. Unlike a cryptographic hash (which changes completely if
// a single byte changes), perceptual hashes stay close for images that look
// similar, so two photos that differ only by resolution, compression or minor
// edits produce hashes with a small Hamming distance.
//
// All functions are stateless and accept an already-decoded cv::Mat (BGR,
// BGRA or grayscale). They are deliberately free of any Qt dependency so the
// detection logic can be unit tested in isolation.
// ---------------------------------------------------------------------------
namespace ImageHash {

// Average hash (aHash): 8x8 mean threshold. Fast, but less robust.
uint64_t averageHash(const cv::Mat& image);

// Difference hash (dHash): compares adjacent pixels. Robust and cheap.
uint64_t differenceHash(const cv::Mat& image);

// Perceptual hash (pHash): DCT-based low-frequency hash. The most robust of
// the three against scaling and JPEG re-compression. Used as the default for
// visual-similarity detection.
uint64_t perceptualHash(const cv::Mat& image);

// Number of differing bits between two 64-bit hashes (0 == identical).
int hammingDistance(uint64_t a, uint64_t b);

} // namespace ImageHash
