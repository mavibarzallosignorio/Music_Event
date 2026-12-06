#ifndef PURCHASE_H
#define PURCHASE_H

#include <string>
#include <vector>

#include <Wt/Dbo/Dbo.h>
#include <Wt/Dbo/WtSqlTraits.h>
#include <Wt/WDate.h>
#include <Wt/WDateTime.h>

namespace dbo = Wt::Dbo;

class Customer;
class Event;
class Ticket;

/** One completed checkout. Event details and total are saved at the time of purchase. */
class Purchase : public dbo::Dbo<Purchase> {
public:
    Purchase();
    Purchase(dbo::ptr<Customer> customer, dbo::ptr<Event> event, double total);

    const std::string& getEventTitle() const;
    const Wt::WDate& getEventDate() const;
    const Wt::WDateTime& getPurchasedAt() const;
    double getTotal() const;
    dbo::ptr<Customer> getCustomer() const;
    dbo::ptr<Event> getEvent() const;
    std::vector<dbo::ptr<Ticket>> getTickets() const;

    template <class Action>
    void persist(Action& a) {
        dbo::field(a, eventTitle, "event_title");
        dbo::field(a, eventDate, "event_date");
        dbo::field(a, purchasedAt, "purchased_at");
        dbo::field(a, total, "total");
        dbo::belongsTo(a, customer, "customer");
        dbo::belongsTo(a, event, "event");
        dbo::hasMany(a, tickets, dbo::ManyToOne, "purchase");
    }

private:
    std::string eventTitle;
    Wt::WDate eventDate;
    Wt::WDateTime purchasedAt;
    double total = 0.0;
    dbo::ptr<Customer> customer;
    dbo::ptr<Event> event;
    dbo::collection<dbo::ptr<Ticket>> tickets;
};

DBO_EXTERN_TEMPLATES(Purchase)

#endif // PURCHASE_H
