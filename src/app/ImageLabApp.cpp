#include "app/ImageLabApp.h"

#include <cctype>
#include <iostream>

#include "core/PathUtils.h"
#include "filters/Filter.h"
#include "image/NetpbmIO.h"

namespace imagelab {

namespace {

void printImageSize(std::ostream& output, const Image& image) {
    output << image.width() << "x" << image.height();
}

bool parseIndex(const String& token, std::size_t& index) {
    bool ok = false;
    const int value = token.toInt(ok);
    if (!ok || value < 0) {
        return false;
    }
    index = static_cast<std::size_t>(value);
    return true;
}

void printPipeline(const ImageDocument& document, std::ostream& output) {
    output << document.displayName().c_str() << ":\n";
    if (document.pipeline().empty()) {
        output << "  No pending filters.\n";
        return;
    }
    for (std::size_t i = 0; i < document.pipeline().size(); ++i) {
        output << "  [" << i << "] " << document.pipeline().at(i).description().c_str() << '\n';
    }
}

} // namespace

void ImageLabApp::run(std::istream& input, std::ostream& output) {
    output << "ImageLab ready. Type 'help' for commands.\n";

    while (input) {
        output << "> ";
        output.flush();
        String line = String::readLine(input);
        if (!input && line.empty()) {
            break;
        }
        if (!execute(line, output)) {
            break;
        }
    }
}

bool ImageLabApp::execute(const String& line, std::ostream& output) {
    Vector<String> tokens = splitCommandLine(line);
    if (tokens.empty()) {
        return true;
    }

    String command = normalizedCommand(tokens[0]);

    if (command == String("quit") || command == String("exit")) {
        output << "Goodbye. Unsaved changes are discarded.\n";
        return false;
    }
    if (command == String("help")) {
        printHelp(output);
    } else if (command == String("load")) {
        handleLoad(tokens, output);
    } else if (command == String("add-filter")) {
        handleAddFilter(tokens, output);
    } else if (command == String("remove-filter")) {
        handleRemoveFilter(tokens, output);
    } else if (command == String("show-filters")) {
        handleShowFilters(tokens, output);
    } else if (command == String("show-all-filters")) {
        handleShowAllFilters(output);
    } else if (command == String("run")) {
        handleRun(tokens, output);
    } else if (command == String("run-all")) {
        handleRunAll(output);
    } else if (command == String("save")) {
        handleSave(tokens, output);
    } else {
        output << "Error: Unknown command '" << tokens[0].c_str() << "'.\n";
    }

    return true;
}

void ImageLabApp::handleLoad(const Vector<String>& tokens, std::ostream& output) {
    if (tokens.size() < 2) {
        output << "Error: load requires at least one image path.\n";
        return;
    }

    for (std::size_t i = 1; i < tokens.size(); ++i) {
        Image image;
        String error;
        if (!NetpbmIO::load(tokens[i], image, error)) {
            output << "Error: Could not load '" << tokens[i].c_str() << "': " << error.c_str() << '\n';
            continue;
        }

        documents_.pushBack(ImageDocument(tokens[i], image));
        output << "Loaded: " << path::fileName(tokens[i]).c_str() << " (";
        printImageSize(output, image);
        output << ")\n";
    }
}

void ImageLabApp::handleAddFilter(const Vector<String>& tokens, std::ostream& output) {
    if (tokens.size() < 3) {
        output << "Error: add-filter requires <image> <filter> [args...].\n";
        return;
    }

    ImageDocument* document = findDocument(tokens[1]);
    if (!document) {
        output << "Error: Image '" << tokens[1].c_str() << "' not loaded.\n";
        return;
    }

    String error;
    Filter* filter = FilterFactory::create(tokens, 2, error);
    if (!filter) {
        output << "Error: " << error.c_str() << '\n';
        return;
    }

    const std::size_t index = document->pipeline().size();
    String description = filter->description();
    document->pipeline().add(filter);
    output << "Added filter '" << description.c_str() << "' to '" << document->displayName().c_str()
           << "' (index " << index << ")\n";
}

void ImageLabApp::handleRemoveFilter(const Vector<String>& tokens, std::ostream& output) {
    if (tokens.size() != 3) {
        output << "Error: remove-filter requires <image> <filter-index>.\n";
        return;
    }

    ImageDocument* document = findDocument(tokens[1]);
    if (!document) {
        output << "Error: Image '" << tokens[1].c_str() << "' not loaded.\n";
        return;
    }

    std::size_t index = 0;
    if (!parseIndex(tokens[2], index)) {
        output << "Error: Filter index must be a non-negative integer.\n";
        return;
    }

    if (!document->pipeline().remove(index)) {
        output << "Error: No filter at index " << index << ".\n";
        return;
    }

    output << "Removed filter " << index << " from '" << document->displayName().c_str() << "'.\n";
}

void ImageLabApp::handleShowFilters(const Vector<String>& tokens, std::ostream& output) const {
    if (tokens.size() != 2) {
        output << "Error: show-filters requires <image>.\n";
        return;
    }

    const ImageDocument* document = findDocument(tokens[1]);
    if (!document) {
        output << "Error: Image '" << tokens[1].c_str() << "' not loaded.\n";
        return;
    }

    printPipeline(*document, output);
}

void ImageLabApp::handleShowAllFilters(std::ostream& output) const {
    if (documents_.empty()) {
        output << "No images loaded.\n";
        return;
    }

    for (std::size_t i = 0; i < documents_.size(); ++i) {
        printPipeline(documents_[i], output);
    }
}

void ImageLabApp::handleRun(const Vector<String>& tokens, std::ostream& output) {
    if (tokens.size() != 2) {
        output << "Error: run requires <image>.\n";
        return;
    }

    ImageDocument* document = findDocument(tokens[1]);
    if (!document) {
        output << "Error: Image '" << tokens[1].c_str() << "' not loaded.\n";
        return;
    }

    String savedPath;
    String error;
    if (!document->applyAndSave(String(), savedPath, error)) {
        output << "Error: Could not run pipeline for '" << document->displayName().c_str() << "': "
               << error.c_str() << '\n';
        return;
    }

    output << "Saved: " << savedPath.c_str() << '\n';
}

void ImageLabApp::handleRunAll(std::ostream& output) {
    if (documents_.empty()) {
        output << "Error: No images loaded.\n";
        return;
    }

    output << "Running pipeline for " << documents_.size() << " image(s)...\n";
    for (std::size_t i = 0; i < documents_.size(); ++i) {
        String savedPath;
        String error;
        if (documents_[i].applyAndSave(String(), savedPath, error)) {
            output << "  Saved: " << savedPath.c_str() << '\n';
        } else {
            output << "  Error for '" << documents_[i].displayName().c_str() << "': " << error.c_str() << '\n';
        }
    }
}

void ImageLabApp::handleSave(const Vector<String>& tokens, std::ostream& output) {
    if (tokens.size() < 2 || tokens.size() > 3) {
        output << "Error: save requires <image> [output-name].\n";
        return;
    }

    ImageDocument* document = findDocument(tokens[1]);
    if (!document) {
        output << "Error: Image '" << tokens[1].c_str() << "' not loaded.\n";
        return;
    }

    const String outputName = tokens.size() == 3 ? tokens[2] : String();
    String savedPath;
    String error;
    if (!document->applyAndSave(outputName, savedPath, error)) {
        output << "Error: Could not save '" << document->displayName().c_str() << "': " << error.c_str() << '\n';
        return;
    }

    output << "Saved: " << savedPath.c_str() << '\n';
}

void ImageLabApp::printHelp(std::ostream& output) const {
    output
        << "Commands:\n"
        << "  load <path> [more-paths...]\n"
        << "  add-filter <image> <filter> [args...]\n"
        << "  remove-filter <image> <filter-index>\n"
        << "  show-filters <image>\n"
        << "  show-all-filters\n"
        << "  run <image>\n"
        << "  run-all\n"
        << "  save <image> [output-name]\n"
        << "  quit\n"
        << "Filters: blur, sharpen, negative, normalize, threshold <0-255>, sobel, sobel threshold <0-255>\n";
}

ImageDocument* ImageLabApp::findDocument(const String& reference) {
    for (std::size_t i = 0; i < documents_.size(); ++i) {
        if (documents_[i].matches(reference)) {
            return &documents_[i];
        }
    }
    return nullptr;
}

const ImageDocument* ImageLabApp::findDocument(const String& reference) const {
    for (std::size_t i = 0; i < documents_.size(); ++i) {
        if (documents_[i].matches(reference)) {
            return &documents_[i];
        }
    }
    return nullptr;
}

Vector<String> splitCommandLine(const String& line) {
    Vector<String> tokens;
    String current;
    bool inQuotes = false;
    char quote = '\0';

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (inQuotes) {
            if (ch == quote) {
                inQuotes = false;
            } else {
                current.pushBack(ch);
            }
            continue;
        }

        if (ch == '"' || ch == '\'') {
            inQuotes = true;
            quote = ch;
            continue;
        }

        if (std::isspace(static_cast<unsigned char>(ch))) {
            if (!current.empty()) {
                tokens.pushBack(current);
                current.clear();
            }
            continue;
        }

        current.pushBack(ch);
    }

    if (!current.empty()) {
        tokens.pushBack(current);
    }

    return tokens;
}

String normalizedCommand(const String& command) {
    String result = command.trimmed().toLower();
    if (result.startsWith('-')) {
        return result.substring(1, result.size() - 1);
    }
    return result;
}

} // namespace imagelab
