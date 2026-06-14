#pragma once

#include "core/String.h"
#include "filters/Filter.h"
#include "image/Image.h"

namespace imagelab {

class ImageDocument {
public:
    ImageDocument() = default;
    ImageDocument(const String& sourcePath, const Image& image);

    const String& sourcePath() const;
    const String& displayName() const;
    const Image& image() const;
    Image& image();

    FilterPipeline& pipeline();
    const FilterPipeline& pipeline() const;

    bool matches(const String& reference) const;
    bool applyAndSave(const String& outputName, String& savedPath, String& error);

private:
    String sourcePath_;
    String displayName_;
    Image image_;
    FilterPipeline pipeline_;
};

} // namespace imagelab
