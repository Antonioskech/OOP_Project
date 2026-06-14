#pragma once

#include <cstddef>
#include <iosfwd>

namespace imagelab {

class String {
public:
    String();
    String(const char* text);
    String(const char* text, std::size_t length);
    String(const String& other);
    String(String&& other) noexcept;
    ~String();

    String& operator=(const String& other);
    String& operator=(String&& other) noexcept;
    String& operator=(const char* text);

    const char* c_str() const;
    char* data();
    std::size_t size() const;
    bool empty() const;

    void clear();
    void reserve(std::size_t newCapacity);
    void pushBack(char ch);
    void append(const char* text);
    void append(const String& text);
    void appendInt(int value);

    String substring(std::size_t start, std::size_t length) const;
    String toLower() const;
    String trimmed() const;
    int toInt(bool& ok) const;

    bool startsWith(char ch) const;
    bool equalsIgnoreCase(const char* text) const;

    char operator[](std::size_t index) const;
    char& operator[](std::size_t index);

    friend bool operator==(const String& lhs, const String& rhs);
    friend bool operator!=(const String& lhs, const String& rhs);

    static String readLine(std::istream& input);

private:
    void free();
    void copyFrom(const String& other);
    void moveFrom(String&& other);
    void assign(const char* text, std::size_t length);
    void ensureCapacityFor(std::size_t requiredSize);

    char* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

} // namespace imagelab
