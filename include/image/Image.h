#pragma once

#include <cstddef>

#include "core/Vector.hpp"

namespace imagelab {

enum class ImageKind {
    Bitmap,
    Grayscale,
    Color
};

class Image {
public:
    Image() = default;
    Image(std::size_t width, std::size_t height, ImageKind kind);

    std::size_t width() const;
    std::size_t height() const;
    std::size_t channels() const;
    ImageKind kind() const;

    bool empty() const;
    void reset(std::size_t width, std::size_t height, ImageKind kind);

    unsigned char get(std::size_t x, std::size_t y, std::size_t channel = 0) const;
    unsigned char getClamped(int x, int y, std::size_t channel = 0) const;
    void set(std::size_t x, std::size_t y, std::size_t channel, unsigned char value);
    void setGray(std::size_t x, std::size_t y, unsigned char value);

    unsigned char luminance(std::size_t x, std::size_t y) const;
    unsigned char luminanceClamped(int x, int y) const;

    Vector<unsigned char>& pixels();
    const Vector<unsigned char>& pixels() const;

private:
    std::size_t index(std::size_t x, std::size_t y, std::size_t channel) const;

    std::size_t width_ = 0;
    std::size_t height_ = 0;
    std::size_t channels_ = 0;
    ImageKind kind_ = ImageKind::Grayscale;
    Vector<unsigned char> pixels_;
};

const char* extensionFor(ImageKind kind);

} // namespace imagelab
