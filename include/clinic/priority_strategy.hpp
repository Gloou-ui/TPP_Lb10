#pragma once

#include <memory>
#include <string>

namespace clinic {

struct PriorityParameters {
    double urgency{};
    double waiting{};
    double priorityCategory{};
};

class PriorityStrategy {
public:
    virtual ~PriorityStrategy() = default;
    virtual double calculate(const PriorityParameters& parameters) const = 0;
    virtual std::string name() const = 0;
};

class MaximumNormalizedStrategy final : public PriorityStrategy {
public:
    double calculate(const PriorityParameters& parameters) const override;
    std::string name() const override;
};

class WeightedSumStrategy final : public PriorityStrategy {
public:
    double calculate(const PriorityParameters& parameters) const override;
    std::string name() const override;
};

class NormalizedWeightedSumStrategy final : public PriorityStrategy {
public:
    double calculate(const PriorityParameters& parameters) const override;
    std::string name() const override;
};

class PriorityCalculator {
public:
    explicit PriorityCalculator(std::shared_ptr<PriorityStrategy> strategy);

    void setStrategy(std::shared_ptr<PriorityStrategy> strategy);
    double calculate(const PriorityParameters& parameters) const;
    std::string strategyName() const;

private:
    std::shared_ptr<PriorityStrategy> strategy_;
};

}
