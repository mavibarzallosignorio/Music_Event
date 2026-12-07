#ifndef PRICING_H
#define PRICING_H

#include <vector>

#include "Discount.h"
#include "DiscountedItem.h"
#include "LineItem.h"
#include "TicketLineItem.h"

namespace Pricing {

// Store $50.00 as 5000 cents to avoid floating-point rounding errors.
using Cents = long long;

enum class PersonalDiscount { None, Student, Senior };

/** The settings a manager chooses for one event. A zero rate means off. */
struct DiscountRules {
    // Rates use hundredths of a percent: 10% = 1000, 10.25% = 1025.
    // A rate of 0 turns that discount off.
    int studentRate = 0;
    int seniorRate = 0;
    int minimumAge = 65;
    int groupRate = 0;
    int minimumTickets = 5;

    /** Checks the rates and the minimum age and ticket count. */
    void validate() const;
};

/** One requested ticket, including the personal discount the customer chose. */
struct TicketSelection {
    Cents basePrice;
    PersonalDiscount personalDiscount = PersonalDiscount::None;
    int reportedAge = 0; // Only used for senior tickets.
};

/** The price of one ticket before and after its personal discount. */
struct TicketQuote {
    Cents basePrice;
    PersonalDiscount personalDiscount;
    Cents afterPersonal;
};

/** The prices and savings for an order. This does not reserve any seats. */
struct OrderQuote {
    std::vector<TicketQuote> tickets;
    Cents baseSubtotal = 0;
    Cents afterPersonal = 0;
    Cents groupSavings = 0;
    Cents total = 0;
};

/**
 * Prices tickets from all sections of one event. Student or senior discounts
 * are applied to each ticket first, then the group discount is checked.
 * @param tickets one selection for each requested ticket
 * @param rules the saved discount settings for this event
 * @return the ticket prices, group savings and final order total in cents
 */
OrderQuote quoteOrder(const std::vector<TicketSelection>& tickets,
                      const DiscountRules& rules);

} // namespace Pricing

#endif // PRICING_H
