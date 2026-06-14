#include "image/NetpbmIO.h"

#include <cctype>
#include <fstream>

namespace imagelab {

namespace {

class TokenReader {
public:
    explicit TokenReader(std::istream& input) : input_(input) {}

    bool next(String& token) {
        token.clear();
        char ch = '\0';

        while (input_.get(ch)) {
            if (ch == '#') {
                skipComment();
                continue;
            }
            if (!std::isspace(static_cast<unsigned char>(ch))) {
                token.pushBack(ch);
                break;
            }
        }

        if (token.empty()) {
            return false;
        }

        while (input_.get(ch)) {
            if (ch == '#') {
                skipComment();
                break;
            }
            if (std::isspace(static_cast<unsigned char>(ch))) {
                if (ch == '\r' && input_.peek() == '\n') {
                    input_.get();
                }
                break;
            }
            token.pushBack(ch);
        }

        return true;
    }

    void consumeBinarySeparator() {}

private:
    void skipComment() {
        char ch = '\0';
        while (input_.get(ch)) {
            if (ch == '\n' || ch == '\r') {
                break;
            }
        }
    }

    std::istream& input_;
};

bool readInt(TokenReader& reader, int& value) {
    String token;
    if (!reader.next(token)) {
        return false;
    }
    bool ok = false;
    value = token.toInt(ok);
    return ok;
}

unsigned char scaleToByte(int value, int maxValue) {
    if (maxValue <= 0) {
        return 0;
    }
    if (value < 0) {
        value = 0;
    }
    if (value > maxValue) {
        value = maxValue;
    }
    return static_cast<unsigned char>((value * 255 + maxValue / 2) / maxValue);
}

bool writeHeader(std::ofstream& output, const char* magic, const Image& image) {
    output << magic << '\n' << image.width() << ' ' << image.height() << '\n';
    if (image.kind() != ImageKind::Bitmap) {
        output << "255\n";
    }
    return static_cast<bool>(output);
}

} // namespace

bool NetpbmIO::load(const String& path, Image& image, String& error) {
    std::ifstream input(path.c_str(), std::ios::binary);
    if (!input) {
        error = "Cannot open image file.";
        return false;
    }

    TokenReader reader(input);
    String magic;
    if (!reader.next(magic)) {
        error = "Missing NETpbm magic number.";
        return false;
    }

    int width = 0;
    int height = 0;
    if (!readInt(reader, width) || !readInt(reader, height) || width <= 0 || height <= 0) {
        error = "Invalid image dimensions.";
        return false;
    }

    const bool asciiBitmap = magic == String("P1");
    const bool asciiGray = magic == String("P2");
    const bool asciiColor = magic == String("P3");
    const bool binaryBitmap = magic == String("P4");
    const bool binaryGray = magic == String("P5");
    const bool binaryColor = magic == String("P6");

    if (!asciiBitmap && !asciiGray && !asciiColor && !binaryBitmap && !binaryGray && !binaryColor) {
        error = "Unsupported NETpbm magic number.";
        return false;
    }

    int maxValue = 1;
    if (!asciiBitmap && !binaryBitmap) {
        if (!readInt(reader, maxValue) || maxValue <= 0 || maxValue > 65535) {
            error = "Invalid color max value.";
            return false;
        }
    }

    ImageKind kind = ImageKind::Bitmap;
    if (asciiGray || binaryGray) {
        kind = ImageKind::Grayscale;
    } else if (asciiColor || binaryColor) {
        kind = ImageKind::Color;
    }

    image.reset(static_cast<std::size_t>(width), static_cast<std::size_t>(height), kind);

    const std::size_t pixelCount = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    if (asciiBitmap || asciiGray || asciiColor) {
        const std::size_t componentCount = pixelCount * image.channels();
        for (std::size_t i = 0; i < componentCount; ++i) {
            int value = 0;
            if (!readInt(reader, value)) {
                error = "Unexpected end of ASCII pixel data.";
                return false;
            }
            if (asciiBitmap) {
                image.pixels()[i] = value == 0 ? 255 : 0;
            } else {
                image.pixels()[i] = scaleToByte(value, maxValue);
            }
        }
        return true;
    }

    reader.consumeBinarySeparator();

    if (binaryBitmap) {
        const int bytesPerRow = (width + 7) / 8;
        for (int y = 0; y < height; ++y) {
            for (int byteIndex = 0; byteIndex < bytesPerRow; ++byteIndex) {
                const int packed = input.get();
                if (packed == EOF) {
                    error = "Unexpected end of binary PBM data.";
                    return false;
                }
                for (int bit = 0; bit < 8; ++bit) {
                    const int x = byteIndex * 8 + bit;
                    if (x >= width) {
                        break;
                    }
                    const bool black = (packed & (1 << (7 - bit))) != 0;
                    image.setGray(static_cast<std::size_t>(x), static_cast<std::size_t>(y), black ? 0 : 255);
                }
            }
        }
        return true;
    }

    const std::size_t componentCount = pixelCount * image.channels();
    if (maxValue <= 255) {
        for (std::size_t i = 0; i < componentCount; ++i) {
            const int value = input.get();
            if (value == EOF) {
                error = "Unexpected end of binary pixel data.";
                return false;
            }
            image.pixels()[i] = scaleToByte(value, maxValue);
        }
        return true;
    }

    for (std::size_t i = 0; i < componentCount; ++i) {
        const int high = input.get();
        const int low = input.get();
        if (high == EOF || low == EOF) {
            error = "Unexpected end of 16-bit binary pixel data.";
            return false;
        }
        image.pixels()[i] = scaleToByte(high * 256 + low, maxValue);
    }
    return true;
}

bool NetpbmIO::save(const String& path, const Image& image, String& error) {
    if (image.empty()) {
        error = "Cannot save an empty image.";
        return false;
    }

    std::ofstream output(path.c_str(), std::ios::binary);
    if (!output) {
        error = "Cannot open output file.";
        return false;
    }

    if (image.kind() == ImageKind::Color) {
        writeHeader(output, "P3", image);
        for (std::size_t y = 0; y < image.height(); ++y) {
            for (std::size_t x = 0; x < image.width(); ++x) {
                output << static_cast<int>(image.get(x, y, 0)) << ' '
                       << static_cast<int>(image.get(x, y, 1)) << ' '
                       << static_cast<int>(image.get(x, y, 2)) << "  ";
            }
            output << '\n';
        }
    } else if (image.kind() == ImageKind::Grayscale) {
        writeHeader(output, "P2", image);
        for (std::size_t y = 0; y < image.height(); ++y) {
            for (std::size_t x = 0; x < image.width(); ++x) {
                output << static_cast<int>(image.get(x, y)) << ' ';
            }
            output << '\n';
        }
    } else {
        writeHeader(output, "P1", image);
        for (std::size_t y = 0; y < image.height(); ++y) {
            for (std::size_t x = 0; x < image.width(); ++x) {
                output << (image.get(x, y) >= 128 ? 0 : 1) << ' ';
            }
            output << '\n';
        }
    }

    if (!output) {
        error = "Failed while writing output file.";
        return false;
    }

    return true;
}

} // namespace imagelab
