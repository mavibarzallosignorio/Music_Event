#include "DiscountedItem.h"

namespace Pricing {

DiscountedItem::DiscountedItem(const LineItem& lineItem, Discount discount)
    : item(lineItem), discount(discount) {}

long long DiscountedItem::getPrice() const {
    return discount.applyTo(item.getPrice());
}

} // namespace Pricing
