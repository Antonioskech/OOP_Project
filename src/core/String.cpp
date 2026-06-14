#include "core/String.h"

#include <cctype>
#include <istream>
#include <utility>

namespace imagelab {

namespace {

std::size_t cStringLength(const char* text) {
    if (!text) {
        return 0;
    }

    std::size_t length = 0;
    while (text[length] != '\0') {
        ++length;
    }
    return length;
}

void copyCharacters(char* destination, const char* source, std::size_t length) {
    for (std::size_t i = 0; i < length; ++i) {
        destination[i] = source[i];
    }
}

} // namespace

String::String() {
    reserve(1);
    data_[0] = '\0';
}

String::String(const char* text) {
    assign(text ? text : "", cStringLength(text));
}

String::String(const char* text, std::size_t length) {
    assign(text ? text : "", text ? length : 0);
}

String::String(const String& other) {
    copyFrom(other);
}

String::String(String&& other) noexcept {
    moveFrom(std::move(other));
}

String::~String() {
    free();
}

String& String::operator=(const String& other) {
    if (this != &other) {
        free();
        copyFrom(other);
    }
    return *this;
}

String& String::operator=(String&& other) noexcept {
    if (this != &other) {
        free();
        moveFrom(std::move(other));
    }
    return *this;
}

String& String::operator=(const char* text) {
    assign(text ? text : "", cStringLength(text));
    return *this;
}

const char* String::c_str() const {
    return data_ ? data_ : "";
}

char* String::data() {
    return data_;
}

std::size_t String::size() const {
    return size_;
}

bool String::empty() const {
    return size_ == 0;
}

void String::clear() {
    size_ = 0;
    if (data_) {
        data_[0] = '\0';
    }
}

void String::reserve(std::size_t newCapacity) {
    if (newCapacity <= capacity_) {
        return;
    }

    const std::size_t oldSize = size_;
    char* newData = new char[newCapacity];
    if (data_) {
        copyCharacters(newData, data_, oldSize + 1);
    } else {
        newData[0] = '\0';
    }

    free();
    data_ = newData;
    size_ = oldSize;
    capacity_ = newCapacity;
    if (size_ >= capacity_) {
        size_ = capacity_ - 1;
        data_[size_] = '\0';
    }
}

void String::pushBack(char ch) {
    ensureCapacityFor(size_ + 1);
    data_[size_++] = ch;
    data_[size_] = '\0';
}

void String::append(const char* text) {
    if (!text) {
        return;
    }
    const std::size_t length = cStringLength(text);
    ensureCapacityFor(size_ + length);
    copyCharacters(data_ + size_, text, length);
    size_ += length;
    data_[size_] = '\0';
}

void String::append(const String& text) {
    append(text.c_str());
}

void String::appendInt(int value) {
    char buffer[32];
    int index = 0;
    bool negative = value < 0;
    unsigned int number = negative ? static_cast<unsigned int>(-value) : static_cast<unsigned int>(value);

    do {
        buffer[index++] = static_cast<char>('0' + (number % 10));
        number /= 10;
    } while (number > 0);

    if (negative) {
        buffer[index++] = '-';
    }

    for (int i = index - 1; i >= 0; --i) {
        pushBack(buffer[i]);
    }
}

String String::substring(std::size_t start, std::size_t length) const {
    if (start >= size_) {
        return String();
    }
    if (start + length > size_) {
        length = size_ - start;
    }
    return String(data_ + start, length);
}

String String::toLower() const {
    String result;
    result.reserve(size_ + 1);
    for (std::size_t i = 0; i < size_; ++i) {
        result.pushBack(static_cast<char>(std::tolower(static_cast<unsigned char>(data_[i]))));
    }
    return result;
}

String String::trimmed() const {
    std::size_t begin = 0;
    while (begin < size_ && std::isspace(static_cast<unsigned char>(data_[begin]))) {
        ++begin;
    }

    std::size_t end = size_;
    while (end > begin && std::isspace(static_cast<unsigned char>(data_[end - 1]))) {
        --end;
    }

    return substring(begin, end - begin);
}

int String::toInt(bool& ok) const {
    ok = false;
    if (empty()) {
        return 0;
    }

    std::size_t index = 0;
    int sign = 1;
    if (data_[index] == '+' || data_[index] == '-') {
        sign = data_[index] == '-' ? -1 : 1;
        ++index;
    }

    if (index >= size_) {
        return 0;
    }

    int value = 0;
    for (; index < size_; ++index) {
        if (!std::isdigit(static_cast<unsigned char>(data_[index]))) {
            return 0;
        }
        value = value * 10 + (data_[index] - '0');
    }

    ok = true;
    return value * sign;
}

bool String::startsWith(char ch) const {
    return size_ > 0 && data_[0] == ch;
}

bool String::equalsIgnoreCase(const char* text) const {
    if (!text) {
        return false;
    }

    std::size_t i = 0;
    for (; i < size_ && text[i] != '\0'; ++i) {
        if (std::tolower(static_cast<unsigned char>(data_[i])) !=
            std::tolower(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    return i == size_ && text[i] == '\0';
}

char String::operator[](std::size_t index) const {
    return data_[index];
}

char& String::operator[](std::size_t index) {
    return data_[index];
}

String String::readLine(std::istream& input) {
    String line;
    char ch = '\0';
    while (input.get(ch)) {
        if (ch == '\r') {
            if (input.peek() == '\n') {
                input.get();
            }
            break;
        }
        if (ch == '\n') {
            break;
        }
        line.pushBack(ch);
    }
    return line;
}

void String::free() {
    delete[] data_;
    data_ = nullptr;
    size_ = 0;
    capacity_ = 0;
}

void String::copyFrom(const String& other) {
    capacity_ = other.size_ + 1;
    data_ = new char[capacity_];
    copyCharacters(data_, other.c_str(), other.size_);
    data_[other.size_] = '\0';
    size_ = other.size_;
}

void String::moveFrom(String&& other) {
    data_ = other.data_;
    size_ = other.size_;
    capacity_ = other.capacity_;

    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
}

void String::assign(const char* text, std::size_t length) {
    char* newData = new char[length + 1];
    copyCharacters(newData, text, length);
    newData[length] = '\0';

    free();
    data_ = newData;
    size_ = length;
    capacity_ = length + 1;
}

void String::ensureCapacityFor(std::size_t requiredSize) {
    if (requiredSize + 1 <= capacity_) {
        return;
    }

    std::size_t newCapacity = capacity_ == 0 ? 8 : capacity_;
    while (newCapacity <= requiredSize) {
        newCapacity *= 2;
    }
    reserve(newCapacity);
}

bool operator==(const String& lhs, const String& rhs) {
    if (lhs.size_ != rhs.size_) {
        return false;
    }
    for (std::size_t i = 0; i < lhs.size_; ++i) {
        if (lhs.data_[i] != rhs.data_[i]) {
            return false;
        }
    }
    return true;
}

bool operator!=(const String& lhs, const String& rhs) {
    return !(lhs == rhs);
}

} // namespace imagelab
