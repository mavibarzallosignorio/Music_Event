#include "Discount.h"

#include <stdexcept>

namespace Pricing {
namespace {
    const int basisPointScale = 10000;

    long long roundPortion(long long amount, int rate) {
        if (amount < 0) {
            throw std::invalid_argument("The price can't be negative.");
        }
        // split before multiplying so even a large price stays in range
        long long whole = (amount / basisPointScale) * rate;
        long long remainder = (amount % basisPointScale) * rate;
        // adding half the divisor makes half cents round up
        return whole + (remainder + basisPointScale / 2) / basisPointScale;
    }
}

Discount::Discount(int rate) : basisPoints(rate) {
    if (rate <= 0 || rate >= basisPointScale) {
        throw std::invalid_argument("The discount has to be above 0% and below 100%.");
    }
}

long long Discount::applyTo(long long price) const {
    return roundPortion(price, basisPointScale - basisPoints);
}

long long Discount::savingsOn(long long price) const {
    return roundPortion(price, basisPoints);
}

} // namespace Pricing
