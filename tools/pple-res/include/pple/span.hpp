#pragma once
#include <cstddef>
#include <iterator>
#include <type_traits>
#include <vector>

#if defined(__has_include)
#  if __has_include(<span>) && defined(__cpp_lib_span)
#    include <span>
#    define PPLE_HAS_STD_SPAN 1
#  endif
#endif

namespace pple {
#ifdef PPLE_HAS_STD_SPAN
using std::span;
#else
template <typename T>
class span {
public:
    using element_type = T;
    using value_type = std::remove_cv_t<T>;
    using size_type = std::size_t;
    using pointer = T*;
    using iterator = T*;
    using const_iterator = const T*;

    span() = default;
    span(pointer data, size_type size) : data_(data), size_(size) {}
    span(pointer begin, pointer end) : data_(begin), size_(begin ? static_cast<size_type>(end - begin) : 0) {}
    template <typename U, typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
    span(std::vector<U>& v) : data_(v.data()), size_(v.size()) {} // NOLINT
    template <typename U, typename = std::enable_if_t<std::is_convertible_v<const U*, T*>>>
    span(const std::vector<U>& v) : data_(v.data()), size_(v.size()) {} // NOLINT

    pointer data() const { return data_; }
    size_type size() const { return size_; }
    bool empty() const { return size_ == 0; }
    iterator begin() const { return data_; }
    iterator end() const { return data_ + size_; }
    T& operator[](size_type i) const { return data_[i]; }
    span subspan(size_type offset, size_type count = static_cast<size_type>(-1)) const {
        if (offset > size_) offset = size_;
        size_type n = (count == static_cast<size_type>(-1) || offset + count > size_) ? (size_ - offset) : count;
        return span(data_ + offset, n);
    }

private:
    pointer data_ = nullptr;
    size_type size_ = 0;
};
#endif
} // namespace pple
