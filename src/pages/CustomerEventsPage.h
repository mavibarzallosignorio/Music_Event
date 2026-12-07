#pragma once
// CustomerEventsPage: the customer sees the upcoming events, picks one, and then sees the
// seat map and picks how many tickets they want in each section (EventTicketsView).
// Owner: Maria (Venue & tickets page)

#include <Wt/WContainerWidget.h>

/**
 * This is the page for the "Browse events & buy tickets" menu card. It starts out showing a
 * card for every upcoming event, and when the customer clicks "Get tickets" the list gets
 * swapped out for that event's ticket page (EventTicketsView). The "All events" button on the
 * ticket page swaps the list back in.
 *
 * If the customer comes back here from the payment page with "Change my tickets", it opens
 * their event right away instead of the list, with the tickets they already picked.
 *
 * @author (your name here)
 */
class CustomerEventsPage : public Wt::WContainerWidget {
public:
    CustomerEventsPage();

private:
    /** Shows a card for every upcoming event. */
    void showList();

    /** Shows the seat map and ticket list for one event. */
    void showEvent(long long eventId);
};
