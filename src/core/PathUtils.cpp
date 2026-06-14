#include "core/PathUtils.h"

namespace imagelab::path {

static bool isSeparator(char ch) {
    return ch == '/' || ch == '\\';
}

String fileName(const String& path) {
    std::size_t start = 0;
    for (std::size_t i = 0; i < path.size(); ++i) {
        if (isSeparator(path[i])) {
            start = i + 1;
        }
    }
    return path.substring(start, path.size() - start);
}

String directoryName(const String& path) {
    for (std::size_t i = path.size(); i > 0; --i) {
        if (isSeparator(path[i - 1])) {
            return path.substring(0, i);
        }
    }
    return String();
}

String stem(const String& path) {
    String name = fileName(path);
    for (std::size_t i = name.size(); i > 0; --i) {
        if (name[i - 1] == '.') {
            return name.substring(0, i - 1);
        }
    }
    return name;
}

String extensionLower(const String& path) {
    String name = fileName(path);
    for (std::size_t i = name.size(); i > 0; --i) {
        if (name[i - 1] == '.') {
            return name.substring(i - 1, name.size() - (i - 1)).toLower();
        }
    }
    return String();
}

String join(const String& directory, const String& file) {
    if (directory.empty()) {
        return file;
    }
    String result(directory);
    if (!isSeparator(result[result.size() - 1])) {
        result.pushBack('\\');
    }
    result.append(file);
    return result;
}

String ensureExtension(const String& path, const char* extension) {
    if (!extension || extension[0] == '\0') {
        return path;
    }

    String existing = extensionLower(path);
    String wanted(extension);
    if (!wanted.startsWith('.')) {
        String fixed(".");
        fixed.append(wanted);
        wanted = fixed;
    }

    if (existing == wanted.toLower()) {
        return path;
    }

    String result(path);
    result.append(wanted);
    return result;
}

String defaultOutputPath(const String& sourcePath, const String& suffix, const char* extension) {
    String outputName = stem(sourcePath);
    outputName.pushBack('_');
    outputName.append(suffix.empty() ? String("copy") : suffix);
    outputName.append(extension);
    return join(directoryName(sourcePath), outputName);
}

} // namespace imagelab::path
