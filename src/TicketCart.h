#pragma once
// TicketCart: the tickets a customer picked on the event page. It lives in MetsApp (one per
// browser tab) so the picks are still there when the customer moves on to the payment page.
// Owner: Maria (Venue & tickets page)

#include <iomanip>
#include <map>
#include <sstream>
#include <string>

/**
 * Basically a shopping cart for tickets. A purchase can only be for one event (SRS 3.1) so the
 * cart only ever holds one event, and for that event it keeps how many tickets the customer
 * wants in each section. The key of the map is the EventSection id.
 *
 * @author (your name here)
 */
struct TicketCart {
    long long eventId = -1;                 // which event the tickets are for, -1 means empty
    std::map<long long, int> quantities;    // EventSection id -> how many tickets

    // the payment page sets this when the customer clicks "Change my tickets", so the events
    // page knows to open that event again instead of showing the whole list
    bool reopenEvent = false;

    /**
     * Sets how many tickets they want in one section. If it's for a different event than
     * what's already in the cart, we empty the cart first.
     */
    void set(long long forEventId, long long eventSectionId, int quantity)
    {
        if (forEventId != eventId) {
            quantities.clear();
            eventId = forEventId;
        }
        quantities[eventSectionId] = quantity < 0 ? 0 : quantity;
    }

    /** @return how many tickets they want in a section (0 if they didn't pick any there) */
    int get(long long forEventId, long long eventSectionId) const
    {
        if (forEventId != eventId)
            return 0;
        auto it = quantities.find(eventSectionId);
        return it == quantities.end() ? 0 : it->second;
    }

    /** @return the number of tickets in the cart across all sections */
    int totalTickets() const
    {
        int total = 0;
        for (const auto& item : quantities)
            total += item.second;
        return total;
    }

    bool empty() const { return totalTickets() == 0; }

    void clear()
    {
        eventId = -1;
        quantities.clear();
        reopenEvent = false;
    }
};

/**
 * Turns a price into text with a dollar sign and always 2 decimals, so 399.9 shows up as
 * "$399.90". We use this anywhere money shows up on the screen so it always looks the same.
 */
inline std::string formatMoney(double amount)
{
    std::ostringstream out;
    out << "$" << std::fixed << std::setprecision(2) << amount;
    return out.str();
}
