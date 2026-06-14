#include "app/ImageDocument.h"

#include "core/PathUtils.h"
#include "image/NetpbmIO.h"

namespace imagelab {

namespace {

String explicitOutputPath(const String& outputName, ImageKind kind) {
    if (!path::extensionLower(outputName).empty()) {
        return outputName;
    }
    String result(outputName);
    result.append(extensionFor(kind));
    return result;
}

} // namespace

ImageDocument::ImageDocument(const String& sourcePath, const Image& image)
    : sourcePath_(sourcePath), displayName_(path::fileName(sourcePath)), image_(image) {}

const String& ImageDocument::sourcePath() const {
    return sourcePath_;
}

const String& ImageDocument::displayName() const {
    return displayName_;
}

const Image& ImageDocument::image() const {
    return image_;
}

Image& ImageDocument::image() {
    return image_;
}

FilterPipeline& ImageDocument::pipeline() {
    return pipeline_;
}

const FilterPipeline& ImageDocument::pipeline() const {
    return pipeline_;
}

bool ImageDocument::matches(const String& reference) const {
    return reference == displayName_ || reference == sourcePath_;
}

bool ImageDocument::applyAndSave(const String& outputName, String& savedPath, String& error) {
    Image result = pipeline_.apply(image_);
    String suffix = pipeline_.suffix();
    if (suffix.empty()) {
        suffix = "copy";
    }

    savedPath = outputName.empty()
        ? path::defaultOutputPath(sourcePath_, suffix, extensionFor(result.kind()))
        : explicitOutputPath(outputName, result.kind());

    if (!NetpbmIO::save(savedPath, result, error)) {
        return false;
    }

    image_ = result;
    pipeline_.clear();
    return true;
}

} // namespace imagelab
