#include "Pricing.h"

#include <limits>
#include <stdexcept>

namespace Pricing {
namespace {

    Cents addPrice(Cents subtotal, Cents price) {
        if (price > std::numeric_limits<Cents>::max() - subtotal) {
            throw std::overflow_error("Order subtotal is too large");
        }
        return subtotal + price;
    }

} // namespace

OrderQuote quoteOrder(const std::vector<TicketSelection>& tickets,
                      const DiscountRules& rules) {
    rules.validate();

    OrderQuote quote;
    quote.tickets.reserve(tickets.size());
    for (const TicketSelection& selection : tickets) {
        const TicketLineItem ticket(selection.basePrice);
        Cents afterPersonal = ticket.getPrice();
        switch (selection.personalDiscount) {
        case PersonalDiscount::None:
            break;
        case PersonalDiscount::Student:
            if (rules.studentRate == 0) {
                throw std::invalid_argument("Student discount is disabled for this event");
            }
            afterPersonal = DiscountedItem(ticket, Discount(rules.studentRate)).getPrice();
            break;
        case PersonalDiscount::Senior:
            if (rules.seniorRate == 0 || selection.reportedAge < rules.minimumAge ||
                selection.reportedAge > 120) {
                throw std::invalid_argument("Senior discount is unavailable for this ticket");
            }
            afterPersonal = DiscountedItem(ticket, Discount(rules.seniorRate)).getPrice();
            break;
        default:
            throw std::invalid_argument("Unknown personal discount");
        }
        quote.tickets.push_back({ticket.getPrice(), selection.personalDiscount, afterPersonal});
        quote.baseSubtotal = addPrice(quote.baseSubtotal, ticket.getPrice());
        quote.afterPersonal = addPrice(quote.afterPersonal, afterPersonal);
    }

    // Count tickets from every section, then apply the group discount last.
    if (rules.groupRate > 0 && tickets.size() >= static_cast<std::size_t>(rules.minimumTickets)) {
        quote.groupSavings = Discount(rules.groupRate).savingsOn(quote.afterPersonal);
    }
    quote.total = quote.afterPersonal - quote.groupSavings;
    return quote;
}

void DiscountRules::validate() const {
    if (studentRate < 0 || studentRate >= 10000 ||
        seniorRate < 0 || seniorRate >= 10000 ||
        groupRate < 0 || groupRate >= 10000) {
        throw std::invalid_argument("Use a discount from 0% through 99.99%. Zero means off.");
    }
    if (seniorRate > 0 && (minimumAge < 1 || minimumAge > 120)) {
        throw std::invalid_argument("Senior minimum age must be from 1 through 120.");
    }
    if (groupRate > 0 && minimumTickets < 2) {
        throw std::invalid_argument("Group minimum must be at least two tickets.");
    }
}

} // namespace Pricing


