#include "clinic/priority_strategy.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace clinic {
namespace {

constexpr double URGENCY_WEIGHT = 0.5;
constexpr double WAITING_WEIGHT = 0.3;
constexpr double CATEGORY_WEIGHT = 0.4;

void validate(const PriorityParameters& parameters) {
    if (!std::isfinite(parameters.urgency) ||
        !std::isfinite(parameters.waiting) ||
        !std::isfinite(parameters.priorityCategory) ||
        parameters.urgency < 0.0 || parameters.urgency > 1.0 ||
        parameters.waiting < 0.0 || parameters.waiting > 1.0 ||
        parameters.priorityCategory < 0.0 ||
        parameters.priorityCategory > 1.0) {
        throw std::invalid_argument(
            "Нормовані параметри пріоритету мають належати відрізку [0, 1].");
    }
}

}

double MaximumNormalizedStrategy::calculate(
    const PriorityParameters& parameters) const {
    validate(parameters);
    return std::max({parameters.urgency, parameters.waiting,
                     parameters.priorityCategory});
}

std::string MaximumNormalizedStrategy::name() const {
    return "Максимум нормованих параметрів";
}

double WeightedSumStrategy::calculate(
    const PriorityParameters& parameters) const {
    validate(parameters);
    return URGENCY_WEIGHT * parameters.urgency +
           WAITING_WEIGHT * parameters.waiting +
           CATEGORY_WEIGHT * parameters.priorityCategory;
}

std::string WeightedSumStrategy::name() const {
    return "Зважена сума";
}

double NormalizedWeightedSumStrategy::calculate(
    const PriorityParameters& parameters) const {
    validate(parameters);
    const double weightSum =
        URGENCY_WEIGHT + WAITING_WEIGHT + CATEGORY_WEIGHT;
    return (URGENCY_WEIGHT * parameters.urgency +
            WAITING_WEIGHT * parameters.waiting +
            CATEGORY_WEIGHT * parameters.priorityCategory) /
           weightSum;
}

std::string NormalizedWeightedSumStrategy::name() const {
    return "Нормована зважена сума";
}

PriorityCalculator::PriorityCalculator(
    std::shared_ptr<PriorityStrategy> strategy)
    : strategy_(std::move(strategy)) {
    if (!strategy_) {
        throw std::invalid_argument("Стратегія пріоритету не може бути порожньою.");
    }
}

void PriorityCalculator::setStrategy(
    std::shared_ptr<PriorityStrategy> strategy) {
    if (!strategy) {
        throw std::invalid_argument("Стратегія пріоритету не може бути порожньою.");
    }
    strategy_ = std::move(strategy);
}

double PriorityCalculator::calculate(
    const PriorityParameters& parameters) const {
    return strategy_->calculate(parameters);
}

std::string PriorityCalculator::strategyName() const {
    return strategy_->name();
}

}
