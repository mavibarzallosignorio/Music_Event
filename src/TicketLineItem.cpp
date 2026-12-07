#include "TicketLineItem.h"

#include <stdexcept>

namespace Pricing {

TicketLineItem::TicketLineItem(long long price) : basePrice(price) {
    if (price <= 0) {
        throw std::invalid_argument("The ticket price has to be above zero.");
    }
}

long long TicketLineItem::getPrice() const {
    return basePrice;
}

} // namespace Pricing
