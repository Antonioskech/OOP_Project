#pragma once

#include <cstddef>
#include <utility>

namespace imagelab {

template <typename T>
class Vector {
public:
    Vector() = default;

    explicit Vector(std::size_t count)
        : data_(count ? new T[count] : nullptr), size_(count), capacity_(count) {}

    Vector(const Vector& other) {
        copyFrom(other);
    }

    Vector(Vector&& other) noexcept {
        moveFrom(std::move(other));
    }

    ~Vector() {
        free();
    }

    Vector& operator=(const Vector& other) {
        if (this != &other) {
            copyFrom(other);
        }
        return *this;
    }

    Vector& operator=(Vector&& other) noexcept {
        if (this != &other) {
            free();
            moveFrom(std::move(other));
        }
        return *this;
    }

    void reserve(std::size_t newCapacity) {
        if (newCapacity <= capacity_) {
            return;
        }

        const std::size_t oldSize = size_;
        T* newData = new T[newCapacity];
        for (std::size_t i = 0; i < size_; ++i) {
            newData[i] = std::move(data_[i]);
        }

        free();
        data_ = newData;
        size_ = oldSize;
        capacity_ = newCapacity;
    }

    void pushBack(const T& value) {
        ensureCapacityForOneMore();
        data_[size_++] = value;
    }

    void pushBack(T&& value) {
        ensureCapacityForOneMore();
        data_[size_++] = std::move(value);
    }

    void popBack() {
        if (size_ > 0) {
            --size_;
        }
    }

    void erase(std::size_t index) {
        if (index >= size_) {
            return;
        }
        for (std::size_t i = index + 1; i < size_; ++i) {
            data_[i - 1] = std::move(data_[i]);
        }
        --size_;
    }

    void clear() {
        size_ = 0;
    }

    void resize(std::size_t newSize) {
        reserve(newSize);
        size_ = newSize;
    }

    void swap(Vector& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    T& operator[](std::size_t index) {
        return data_[index];
    }

    const T& operator[](std::size_t index) const {
        return data_[index];
    }

    T* data() {
        return data_;
    }

    const T* data() const {
        return data_;
    }

    std::size_t size() const {
        return size_;
    }

    std::size_t capacity() const {
        return capacity_;
    }

    bool empty() const {
        return size_ == 0;
    }

private:
    void free() {
        delete[] data_;
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
    }

    void copyFrom(const Vector& other) {
        Vector copy;
        copy.data_ = other.capacity_ ? new T[other.capacity_] : nullptr;
        copy.capacity_ = other.capacity_;

        for (std::size_t i = 0; i < other.size_; ++i) {
            copy.data_[i] = other.data_[i];
        }
        copy.size_ = other.size_;

        free();
        moveFrom(std::move(copy));
    }

    void moveFrom(Vector&& other) noexcept {
        data_ = other.data_;
        size_ = other.size_;
        capacity_ = other.capacity_;

        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    void ensureCapacityForOneMore() {
        if (size_ == capacity_) {
            reserve(capacity_ == 0 ? 4 : capacity_ * 2);
        }
    }

    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

} // namespace imagelab
