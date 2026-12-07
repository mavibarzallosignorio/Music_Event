#ifndef TICKETLINEITEM_H
#define TICKETLINEITEM_H

#include "LineItem.h"

namespace Pricing {

/** A ticket's regular price before any personal discount is applied. */
class TicketLineItem : public LineItem {
public:
    /** Makes a ticket with a positive price in cents. */
    explicit TicketLineItem(long long price);

    /** @return the ticket's regular price */
    long long getPrice() const override;

private:
    long long basePrice;
};

} // namespace Pricing

#endif // TICKETLINEITEM_H
