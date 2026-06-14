#pragma once

#include <iosfwd>

#include "app/ImageDocument.h"
#include "core/String.h"
#include "core/Vector.hpp"

namespace imagelab {

class ImageLabApp {
public:
    void run(std::istream& input, std::ostream& output);

private:
    bool execute(const String& line, std::ostream& output);

    void handleLoad(const Vector<String>& tokens, std::ostream& output);
    void handleAddFilter(const Vector<String>& tokens, std::ostream& output);
    void handleRemoveFilter(const Vector<String>& tokens, std::ostream& output);
    void handleShowFilters(const Vector<String>& tokens, std::ostream& output) const;
    void handleShowAllFilters(std::ostream& output) const;
    void handleRun(const Vector<String>& tokens, std::ostream& output);
    void handleRunAll(std::ostream& output);
    void handleSave(const Vector<String>& tokens, std::ostream& output);
    void printHelp(std::ostream& output) const;

    ImageDocument* findDocument(const String& reference);
    const ImageDocument* findDocument(const String& reference) const;

    Vector<ImageDocument> documents_;
};

Vector<String> splitCommandLine(const String& line);
String normalizedCommand(const String& command);

} // namespace imagelab
