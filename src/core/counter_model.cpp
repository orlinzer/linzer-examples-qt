#include "core/counter_model.hpp"

namespace linzer::qt_example {

CounterModel::CounterModel(int initial_value) noexcept : value_(initial_value) {}

int CounterModel::value() const noexcept {
    return value_;
}

int CounterModel::increment(int step) noexcept {
    value_ += step;
    return value_;
}

int CounterModel::decrement(int step) noexcept {
    value_ -= step;
    return value_;
}

int CounterModel::reset() noexcept {
    value_ = 0;
    return value_;
}

std::string CounterModel::formatted_summary() const {
    return "Current count: " + std::to_string(value_);
}

} // namespace linzer::qt_example
