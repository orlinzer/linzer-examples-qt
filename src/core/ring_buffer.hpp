#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace linzer::qt_monitor {

template <typename T>
class RingBuffer {
public:
    explicit RingBuffer(std::size_t capacity) : buffer_(capacity) {
        if (capacity == 0) {
            throw std::invalid_argument("RingBuffer capacity must be greater than zero");
        }
    }

    void push(const T& item) {
        if (size_ < buffer_.size()) {
            buffer_[(head_ + size_) % buffer_.size()] = item;
            ++size_;
        } else {
            buffer_[head_] = item;
            head_ = (head_ + 1) % buffer_.size();
        }
    }

    void clear() noexcept {
        head_ = 0;
        size_ = 0;
    }

    [[nodiscard]] std::size_t size() const noexcept { return size_; }
    [[nodiscard]] std::size_t capacity() const noexcept { return buffer_.size(); }
    [[nodiscard]] bool empty() const noexcept { return size_ == 0; }

    [[nodiscard]] const T& at(std::size_t index) const {
        if (index >= size_) {
            throw std::out_of_range("RingBuffer index out of range");
        }
        return buffer_[(head_ + index) % buffer_.size()];
    }

    [[nodiscard]] const T& back() const {
        if (size_ == 0) {
            throw std::out_of_range("RingBuffer is empty");
        }
        return at(size_ - 1);
    }

    [[nodiscard]] std::vector<T> to_vector() const {
        std::vector<T> out;
        out.reserve(size_);
        for (std::size_t i = 0; i < size_; ++i) {
            out.push_back(at(i));
        }
        return out;
    }

private:
    std::vector<T> buffer_;
    std::size_t head_{0};
    std::size_t size_{0};
};

} // namespace linzer::qt_monitor
