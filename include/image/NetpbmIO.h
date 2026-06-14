#pragma once

#include "core/String.h"
#include "image/Image.h"

namespace imagelab {

class NetpbmIO {
public:
    static bool load(const String& path, Image& image, String& error);
    static bool save(const String& path, const Image& image, String& error);
};

} // namespace imagelab
