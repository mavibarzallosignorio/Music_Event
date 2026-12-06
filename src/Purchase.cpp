#include "Purchase.h"

#include "Customer.h"
#include "Event.h"
#include "Ticket.h"

DBO_INSTANTIATE_TEMPLATES(Purchase)

Purchase::Purchase() = default;

Purchase::Purchase(dbo::ptr<Customer> customer, dbo::ptr<Event> event, double total)
    : eventTitle(event->getTitle()), eventDate(event->getEventDate()),
      purchasedAt(Wt::WDateTime::currentDateTime()), total(total),
      customer(customer), event(event) {}

const std::string& Purchase::getEventTitle() const { return eventTitle; }

const Wt::WDate& Purchase::getEventDate() const { return eventDate; }

const Wt::WDateTime& Purchase::getPurchasedAt() const { return purchasedAt; }

double Purchase::getTotal() const { return total; }

dbo::ptr<Customer> Purchase::getCustomer() const { return customer; }

dbo::ptr<Event> Purchase::getEvent() const { return event; }

std::vector<dbo::ptr<Ticket>> Purchase::getTickets() const
{
    return std::vector<dbo::ptr<Ticket>>(tickets.begin(), tickets.end());
}
