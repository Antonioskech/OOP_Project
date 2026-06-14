#pragma once

#include "core/String.h"

namespace imagelab::path {

String fileName(const String& path);
String directoryName(const String& path);
String stem(const String& path);
String extensionLower(const String& path);
String join(const String& directory, const String& fileName);
String ensureExtension(const String& path, const char* extension);
String defaultOutputPath(const String& sourcePath, const String& suffix, const char* extension);

} // namespace imagelab::path
