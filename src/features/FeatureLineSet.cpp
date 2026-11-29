#include "features/FeatureLineSet.h"

#include <stdexcept>
#include <utility>

namespace morph {

void FeatureLineSet::add(const FeatureLinePair& pair) {
    lines_.push_back(pair);
}

void FeatureLineSet::update(
    std::size_t index,
    const FeatureLinePair& pair
) {
    if (index >= lines_.size()) {
        throw std::out_of_range("FeatureLineSet::update: index out of range");
    }
    lines_[index] = pair;
}

void FeatureLineSet::remove(std::size_t index) {
    if (index >= lines_.size()) {
        throw std::out_of_range("FeatureLineSet::remove: index out of range");
    }
    lines_.erase(lines_.begin() + static_cast<std::ptrdiff_t>(index));
}

void FeatureLineSet::clear() {
    lines_.clear();
}

std::size_t FeatureLineSet::size() const noexcept {
    return lines_.size();
}

bool FeatureLineSet::empty() const noexcept {
    return lines_.empty();
}

const FeatureLinePair& FeatureLineSet::at(std::size_t index) const {
    return lines_.at(index);
}

const std::vector<FeatureLinePair>& FeatureLineSet::lines() const noexcept {
    return lines_;
}

} // namespace morph
