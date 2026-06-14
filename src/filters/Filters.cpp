#include "filters/Filter.h"

#include <algorithm>
#include <cmath>

namespace imagelab {

namespace {

unsigned char clampToByte(int value) {
    if (value < 0) {
        return 0;
    }
    if (value > 255) {
        return 255;
    }
    return static_cast<unsigned char>(value);
}

int parseByteValue(const String& token, bool& ok) {
    bool intOk = false;
    const int value = token.toInt(intOk);
    ok = intOk && value >= 0 && value <= 255;
    return value;
}

Image convolve3x3(const Image& input, const int kernel[3][3], int divisor) {
    const bool keepColor = input.kind() == ImageKind::Color;
    Image output(input.width(), input.height(), keepColor ? ImageKind::Color : ImageKind::Grayscale);
    const std::size_t channels = keepColor ? 3 : 1;

    for (std::size_t y = 0; y < input.height(); ++y) {
        for (std::size_t x = 0; x < input.width(); ++x) {
            for (std::size_t c = 0; c < channels; ++c) {
                int sum = 0;
                for (int ky = -1; ky <= 1; ++ky) {
                    for (int kx = -1; kx <= 1; ++kx) {
                        const int sample = keepColor
                            ? input.getClamped(static_cast<int>(x) + kx, static_cast<int>(y) + ky, c)
                            : input.luminanceClamped(static_cast<int>(x) + kx, static_cast<int>(y) + ky);
                        sum += sample * kernel[ky + 1][kx + 1];
                    }
                }

                const int adjusted = divisor == 0 ? sum : (sum >= 0 ? sum + divisor / 2 : sum - divisor / 2) / divisor;
                output.set(x, y, c, clampToByte(adjusted));
            }
        }
    }

    return output;
}

class BlurFilter final : public Filter {
public:
    Image apply(const Image& input) const override {
        const int kernel[3][3] = {
            {1, 1, 1},
            {1, 1, 1},
            {1, 1, 1},
        };
        return convolve3x3(input, kernel, 9);
    }

    String name() const override { return String("blur"); }
    String description() const override { return String("blur"); }
    String suffix() const override { return String("blur"); }
    Filter* clone() const override { return new BlurFilter(*this); }
};

class SharpenFilter final : public Filter {
public:
    Image apply(const Image& input) const override {
        const int kernel[3][3] = {
            {0, -1, 0},
            {-1, 5, -1},
            {0, -1, 0},
        };
        return convolve3x3(input, kernel, 1);
    }

    String name() const override { return String("sharpen"); }
    String description() const override { return String("sharpen"); }
    String suffix() const override { return String("sharpen"); }
    Filter* clone() const override { return new SharpenFilter(*this); }
};

class NegativeFilter final : public Filter {
public:
    Image apply(const Image& input) const override {
        Image output(input.width(), input.height(), input.kind());
        for (std::size_t i = 0; i < input.pixels().size(); ++i) {
            output.pixels()[i] = static_cast<unsigned char>(255 - input.pixels()[i]);
        }
        return output;
    }

    String name() const override { return String("negative"); }
    String description() const override { return String("negative"); }
    String suffix() const override { return String("negative"); }
    Filter* clone() const override { return new NegativeFilter(*this); }
};

class NormalizeFilter final : public Filter {
public:
    Image apply(const Image& input) const override {
        if (input.kind() == ImageKind::Bitmap) {
            return input;
        }

        Image output(input.width(), input.height(), input.kind());
        const std::size_t channels = input.channels();

        for (std::size_t c = 0; c < channels; ++c) {
            int minimum = 255;
            int maximum = 0;
            for (std::size_t y = 0; y < input.height(); ++y) {
                for (std::size_t x = 0; x < input.width(); ++x) {
                    const int value = input.get(x, y, c);
                    minimum = std::min(minimum, value);
                    maximum = std::max(maximum, value);
                }
            }

            for (std::size_t y = 0; y < input.height(); ++y) {
                for (std::size_t x = 0; x < input.width(); ++x) {
                    const int value = input.get(x, y, c);
                    if (maximum == minimum) {
                        output.set(x, y, c, static_cast<unsigned char>(value));
                    } else {
                        output.set(x, y, c, static_cast<unsigned char>((value - minimum) * 255 / (maximum - minimum)));
                    }
                }
            }
        }

        return output;
    }

    String name() const override { return String("normalize"); }
    String description() const override { return String("normalize"); }
    String suffix() const override { return String("normalize"); }
    Filter* clone() const override { return new NormalizeFilter(*this); }
};

class ThresholdFilter final : public Filter {
public:
    explicit ThresholdFilter(int threshold) : threshold_(threshold) {}

    Image apply(const Image& input) const override {
        Image output(input.width(), input.height(), ImageKind::Bitmap);
        for (std::size_t y = 0; y < input.height(); ++y) {
            for (std::size_t x = 0; x < input.width(); ++x) {
                output.setGray(x, y, input.luminance(x, y) >= threshold_ ? 255 : 0);
            }
        }
        return output;
    }

    String name() const override { return String("threshold"); }

    String description() const override {
        String result("threshold(");
        result.appendInt(threshold_);
        result.pushBack(')');
        return result;
    }

    String suffix() const override {
        String result("threshold");
        result.appendInt(threshold_);
        return result;
    }

    Filter* clone() const override { return new ThresholdFilter(*this); }

private:
    int threshold_ = 128;
};

class SobelFilter final : public Filter {
public:
    SobelFilter(bool binaryOutput, int threshold) : binaryOutput_(binaryOutput), threshold_(threshold) {}

    Image apply(const Image& input) const override {
        Image output(input.width(), input.height(), binaryOutput_ ? ImageKind::Bitmap : ImageKind::Grayscale);

        for (std::size_t y = 0; y < input.height(); ++y) {
            for (std::size_t x = 0; x < input.width(); ++x) {
                const int tl = input.luminanceClamped(static_cast<int>(x) - 1, static_cast<int>(y) - 1);
                const int tc = input.luminanceClamped(static_cast<int>(x), static_cast<int>(y) - 1);
                const int tr = input.luminanceClamped(static_cast<int>(x) + 1, static_cast<int>(y) - 1);
                const int ml = input.luminanceClamped(static_cast<int>(x) - 1, static_cast<int>(y));
                const int mr = input.luminanceClamped(static_cast<int>(x) + 1, static_cast<int>(y));
                const int bl = input.luminanceClamped(static_cast<int>(x) - 1, static_cast<int>(y) + 1);
                const int bc = input.luminanceClamped(static_cast<int>(x), static_cast<int>(y) + 1);
                const int br = input.luminanceClamped(static_cast<int>(x) + 1, static_cast<int>(y) + 1);

                const int gx = -tl + tr - 2 * ml + 2 * mr - bl + br;
                const int gy = -tl - 2 * tc - tr + bl + 2 * bc + br;
                const int magnitude = clampToByte(static_cast<int>(std::sqrt(static_cast<double>(gx * gx + gy * gy))));

                output.setGray(x, y, binaryOutput_ ? (magnitude >= threshold_ ? 255 : 0) : static_cast<unsigned char>(magnitude));
            }
        }

        return output;
    }

    String name() const override { return String("sobel"); }

    String description() const override {
        if (!binaryOutput_) {
            return String("sobel(gray)");
        }
        String result("sobel(threshold ");
        result.appendInt(threshold_);
        result.pushBack(')');
        return result;
    }

    String suffix() const override {
        if (!binaryOutput_) {
            return String("sobel");
        }
        String result("sobel_threshold");
        result.appendInt(threshold_);
        return result;
    }

    Filter* clone() const override { return new SobelFilter(*this); }

private:
    bool binaryOutput_ = false;
    int threshold_ = 128;
};

} // namespace

FilterPipeline::FilterPipeline(const FilterPipeline& other) {
    for (std::size_t i = 0; i < other.filters_.size(); ++i) {
        filters_.pushBack(other.filters_[i]->clone());
    }
}

FilterPipeline::FilterPipeline(FilterPipeline&& other) noexcept
    : filters_(std::move(other.filters_)) {}

FilterPipeline::~FilterPipeline() {
    clear();
}

FilterPipeline& FilterPipeline::operator=(const FilterPipeline& other) {
    if (this != &other) {
        FilterPipeline copy(other);
        filters_.swap(copy.filters_);
    }
    return *this;
}

FilterPipeline& FilterPipeline::operator=(FilterPipeline&& other) noexcept {
    if (this != &other) {
        clear();
        filters_ = std::move(other.filters_);
    }
    return *this;
}

void FilterPipeline::add(Filter* filter) {
    filters_.pushBack(filter);
}

bool FilterPipeline::remove(std::size_t index) {
    if (index >= filters_.size()) {
        return false;
    }
    delete filters_[index];
    filters_.erase(index);
    return true;
}

void FilterPipeline::clear() {
    for (std::size_t i = 0; i < filters_.size(); ++i) {
        delete filters_[i];
    }
    filters_.clear();
}

std::size_t FilterPipeline::size() const {
    return filters_.size();
}

bool FilterPipeline::empty() const {
    return filters_.empty();
}

const Filter& FilterPipeline::at(std::size_t index) const {
    return *filters_[index];
}

Image FilterPipeline::apply(const Image& image) const {
    Image result(image);
    for (std::size_t i = 0; i < filters_.size(); ++i) {
        result = filters_[i]->apply(result);
    }
    return result;
}

String FilterPipeline::suffix() const {
    String result;
    for (std::size_t i = 0; i < filters_.size(); ++i) {
        if (i > 0) {
            result.pushBack('_');
        }
        result.append(filters_[i]->suffix());
    }
    return result;
}

Filter* FilterFactory::create(const Vector<String>& tokens, std::size_t filterIndex, String& error) {
    if (filterIndex >= tokens.size()) {
        error = "Missing filter name.";
        return nullptr;
    }

    const String filter = tokens[filterIndex].toLower();
    if (filter == String("blur")) {
        return new BlurFilter();
    }
    if (filter == String("sharpen")) {
        return new SharpenFilter();
    }
    if (filter == String("negative") || filter == String("inversion") || filter == String("invert")) {
        return new NegativeFilter();
    }
    if (filter == String("normalize") || filter == String("normalise")) {
        return new NormalizeFilter();
    }
    if (filter == String("threshold")) {
        if (filterIndex + 1 >= tokens.size()) {
            error = "threshold requires a value from 0 to 255.";
            return nullptr;
        }
        bool ok = false;
        const int threshold = parseByteValue(tokens[filterIndex + 1], ok);
        if (!ok) {
            error = "threshold value must be an integer from 0 to 255.";
            return nullptr;
        }
        return new ThresholdFilter(threshold);
    }
    if (filter == String("sobel")) {
        if (filterIndex + 1 >= tokens.size()) {
            return new SobelFilter(false, 128);
        }

        const String mode = tokens[filterIndex + 1].toLower();
        if (mode == String("gray") || mode == String("grey")) {
            return new SobelFilter(false, 128);
        }

        bool thresholdOk = false;
        int threshold = 128;
        if (mode == String("threshold") || mode == String("binary") || mode == String("pbm")) {
            if (filterIndex + 2 >= tokens.size()) {
                error = "sobel threshold requires a value from 0 to 255.";
                return nullptr;
            }
            threshold = parseByteValue(tokens[filterIndex + 2], thresholdOk);
        } else {
            threshold = parseByteValue(tokens[filterIndex + 1], thresholdOk);
        }

        if (!thresholdOk) {
            error = "sobel mode must be 'gray' or 'threshold <0-255>'.";
            return nullptr;
        }

        return new SobelFilter(true, threshold);
    }

    error = "Unknown filter.";
    return nullptr;
}

} // namespace imagelab
