#include "core/counter_model.hpp"

#include <iostream>

int main() {
    linzer::qt_example::CounterModel model;

    if (model.value() != 0) {
        std::cerr << "Expected initial value 0, got " << model.value() << '\n';
        return 1;
    }

    if (model.increment() != 1 || model.increment(4) != 5) {
        std::cerr << "Unexpected value after increment: " << model.value() << '\n';
        return 1;
    }

    if (model.decrement(2) != 3) {
        std::cerr << "Unexpected value after decrement: " << model.value() << '\n';
        return 1;
    }

    if (model.formatted_summary() != "Current count: 3") {
        std::cerr << "Unexpected formatted summary: " << model.formatted_summary() << '\n';
        return 1;
    }

    if (model.reset() != 0) {
        std::cerr << "Expected 0 after reset, got " << model.value() << '\n';
        return 1;
    }

    return 0;
}
