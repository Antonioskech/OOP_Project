#pragma once

#include <cstddef>

#include "core/String.h"
#include "core/Vector.hpp"
#include "image/Image.h"

namespace imagelab {

class Filter {
public:
    virtual ~Filter() = default;

    virtual Image apply(const Image& input) const = 0;
    virtual String name() const = 0;
    virtual String description() const = 0;
    virtual String suffix() const = 0;
    virtual Filter* clone() const = 0;
};

class FilterPipeline {
public:
    FilterPipeline() = default;
    FilterPipeline(const FilterPipeline& other);
    FilterPipeline(FilterPipeline&& other) noexcept;
    ~FilterPipeline();

    FilterPipeline& operator=(const FilterPipeline& other);
    FilterPipeline& operator=(FilterPipeline&& other) noexcept;

    void add(Filter* filter);
    bool remove(std::size_t index);
    void clear();

    std::size_t size() const;
    bool empty() const;
    const Filter& at(std::size_t index) const;

    Image apply(const Image& image) const;
    String suffix() const;

private:
    Vector<Filter*> filters_;
};

class FilterFactory {
public:
    static Filter* create(const Vector<String>& tokens, std::size_t filterIndex, String& error);
};

} // namespace imagelab
