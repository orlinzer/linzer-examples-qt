#pragma once

#include <string>

namespace linzer::qt_example {

class CounterModel {
public:
    explicit CounterModel(int initial_value = 0) noexcept;

    [[nodiscard]] int value() const noexcept;
    int increment(int step = 1) noexcept;
    int decrement(int step = 1) noexcept;
    int reset() noexcept;
    [[nodiscard]] std::string formatted_summary() const;

private:
    int value_;
};

} // namespace linzer::qt_example
