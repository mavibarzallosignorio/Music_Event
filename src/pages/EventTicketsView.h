#pragma once
// EventTicketsView: one event's ticket page. It shows the event info, the seat map, and a list
// of every section with its price, how many seats are left and a box for how many tickets the
// customer wants. Used by CustomerEventsPage.
// Owner: Maria (Venue & tickets page)

#include <functional>
#include <string>
#include <vector>

#include <Wt/WContainerWidget.h>

class SeatMap;
namespace Wt { class WSpinBox; class WText; }

/**
 * From top to bottom this has:
 *   1. the event info (title, performer, date and time, venue and the description)
 *   2. the seat map next to a legend with every section and how many seats it has
 *   3. a list of the sections, each with its price, the seats available, and a box where they
 *      type how many tickets they want in that section (they can pick from more than one)
 *   4. the total so far and the "Continue to payment" button
 *
 * Every time they change a number it gets saved in the cart (MetsApp::cart()), so the payment
 * page knows what they picked.
 *
 * @author (your name here)
 */
class EventTicketsView : public Wt::WContainerWidget {
public:
    /**
     * @param eventId the event to show
     * @param onBack what to do when they click "All events" (CustomerEventsPage shows the list)
     */
    EventTicketsView(long long eventId, std::function<void()> onBack);

private:
    /** One line of the section list. */
    struct SectionRow {
        long long eventSectionId = 0;
        std::string name;
        double price = 0.0;
        int available = 0;
        Wt::WSpinBox* quantity = nullptr;
    };

    /** Gets called every time the customer changes the number in one of the boxes. */
    void quantityChanged(std::size_t index);

    /** Adds up the tickets and the price and shows it at the bottom. */
    void updateTotal();

    /** Checks everything and goes to the payment page. */
    void continueToPayment();

    long long eventId_;
    std::vector<SectionRow> rows_;
    SeatMap* seatMap_ = nullptr;
    Wt::WText* total_ = nullptr;
    Wt::WText* error_ = nullptr;
};
