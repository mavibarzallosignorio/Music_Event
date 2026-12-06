#ifndef TICKET_H
#define TICKET_H

#include <string>

#include <Wt/Dbo/Dbo.h>

namespace dbo = Wt::Dbo;

class Purchase;

/** A ticket purchased for one seating section, with the price and section saved as snapshots. */
class Ticket : public dbo::Dbo<Ticket> {
public:
    Ticket();
    Ticket(long long eventSectionId, const std::string& sectionName, double pricePaid);

    long long getId() const;
    long long getEventSectionId() const;
    const std::string& getSectionName() const;
    double getPricePaid() const;
    dbo::ptr<Purchase> getPurchase() const;
    void setPurchase(dbo::ptr<Purchase> purchase);

    template <class Action>
    void persist(Action& a) {
        dbo::field(a, eventSectionId, "event_section_id");
        dbo::field(a, sectionName, "section_name");
        dbo::field(a, pricePaid, "price_paid");
        dbo::belongsTo(a, purchase, "purchase");
    }

private:
    long long eventSectionId = 0;
    std::string sectionName;
    double pricePaid = 0.0;
    dbo::ptr<Purchase> purchase;
};

DBO_EXTERN_TEMPLATES(Ticket)

#endif // TICKET_H
