#include "image/Image.h"

#include <algorithm>

namespace imagelab {

Image::Image(std::size_t width, std::size_t height, ImageKind kind) {
    reset(width, height, kind);
}

std::size_t Image::width() const {
    return width_;
}

std::size_t Image::height() const {
    return height_;
}

std::size_t Image::channels() const {
    return channels_;
}

ImageKind Image::kind() const {
    return kind_;
}

bool Image::empty() const {
    return width_ == 0 || height_ == 0 || pixels_.empty();
}

void Image::reset(std::size_t width, std::size_t height, ImageKind kind) {
    width_ = width;
    height_ = height;
    kind_ = kind;
    channels_ = kind == ImageKind::Color ? 3 : 1;
    pixels_.resize(width_ * height_ * channels_);
}

unsigned char Image::get(std::size_t x, std::size_t y, std::size_t channel) const {
    return pixels_[index(x, y, channel)];
}

unsigned char Image::getClamped(int x, int y, std::size_t channel) const {
    if (width_ == 0 || height_ == 0) {
        return 0;
    }

    const int maxX = static_cast<int>(width_ - 1);
    const int maxY = static_cast<int>(height_ - 1);
    const std::size_t safeX = static_cast<std::size_t>(std::clamp(x, 0, maxX));
    const std::size_t safeY = static_cast<std::size_t>(std::clamp(y, 0, maxY));
    const std::size_t safeChannel = std::min(channel, channels_ - 1);
    return get(safeX, safeY, safeChannel);
}

void Image::set(std::size_t x, std::size_t y, std::size_t channel, unsigned char value) {
    pixels_[index(x, y, channel)] = value;
}

void Image::setGray(std::size_t x, std::size_t y, unsigned char value) {
    set(x, y, 0, value);
}

unsigned char Image::luminance(std::size_t x, std::size_t y) const {
    if (channels_ == 1) {
        return get(x, y, 0);
    }

    const int r = get(x, y, 0);
    const int g = get(x, y, 1);
    const int b = get(x, y, 2);
    return static_cast<unsigned char>((299 * r + 587 * g + 114 * b + 500) / 1000);
}

unsigned char Image::luminanceClamped(int x, int y) const {
    if (channels_ == 1) {
        return getClamped(x, y, 0);
    }

    const int r = getClamped(x, y, 0);
    const int g = getClamped(x, y, 1);
    const int b = getClamped(x, y, 2);
    return static_cast<unsigned char>((299 * r + 587 * g + 114 * b + 500) / 1000);
}

Vector<unsigned char>& Image::pixels() {
    return pixels_;
}

const Vector<unsigned char>& Image::pixels() const {
    return pixels_;
}

std::size_t Image::index(std::size_t x, std::size_t y, std::size_t channel) const {
    return (y * width_ + x) * channels_ + channel;
}

const char* extensionFor(ImageKind kind) {
    switch (kind) {
    case ImageKind::Bitmap:
        return ".pbm";
    case ImageKind::Color:
        return ".ppm";
    case ImageKind::Grayscale:
    default:
        return ".pgm";
    }
}

} // namespace imagelab
