#ifndef DISCOUNT_H
#define DISCOUNT_H

namespace Pricing {

/**
 * A percentage taken off a ticket or order. Rates are stored in hundredths of a
 * percent, so 1000 means 10% and 1025 means 10.25%. Prices are in cents.
 */
class Discount {
public:
    /** Makes a discount above 0% and below 100%. */
    explicit Discount(int rate);

    /** @return the price after this discount, rounded to the nearest cent */
    long long applyTo(long long price) const;

    /** @return how much this discount saves, rounded to the nearest cent */
    long long savingsOn(long long price) const;

private:
    int basisPoints;
};

} // namespace Pricing

#endif // DISCOUNT_H
