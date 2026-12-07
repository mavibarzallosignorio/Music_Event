#ifndef DISCOUNTEDITEM_H
#define DISCOUNTEDITEM_H

#include "Discount.h"
#include "LineItem.h"

namespace Pricing {

/**
 * Wraps a LineItem and applies a discount when its price is requested. This is
 * the Decorator from the design. The original item must stay alive while this
 * object uses it.
 */
class DiscountedItem : public LineItem {
public:
    DiscountedItem(const LineItem& lineItem, Discount discount);

    /** @return the wrapped item's price after the discount */
    long long getPrice() const override;

private:
    const LineItem& item;
    Discount discount;
};

} // namespace Pricing

#endif // DISCOUNTEDITEM_H
