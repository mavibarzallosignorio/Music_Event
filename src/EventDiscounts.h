#ifndef EVENTDISCOUNTS_H
#define EVENTDISCOUNTS_H

#include <Wt/Dbo/Dbo.h>

#include "Pricing.h"

namespace dbo = Wt::Dbo;

/**
 * The discount rules saved for one event. These are kept in their own table so
 * adding discounts doesn't change the existing event table. Use an open
 * dbo::Transaction when reading or changing a saved EventDiscounts.
 */
class EventDiscounts : public dbo::Dbo<EventDiscounts> {
public:
    /** Default constructor, Wt::Dbo needs it to load saved rules. */
    EventDiscounts();
    EventDiscounts(long long eventId, const Pricing::DiscountRules& rules);

    /** @return the ID of the event these rules belong to */
    long long getEventId() const;

    /** @return the student, senior and group settings for the event */
    const Pricing::DiscountRules& getRules() const;

    /** Checks the new rules before replacing the saved settings. */
    void setRules(const Pricing::DiscountRules& newRules);

    /** This tells Wt::Dbo what gets saved for an event's discounts. */
    template <class Action>
    void persist(Action& a) {
        dbo::field(a, eventId, "event_id");
        dbo::field(a, rules.studentRate, "student_rate");
        dbo::field(a, rules.seniorRate, "senior_rate");
        dbo::field(a, rules.minimumAge, "minimum_age");
        dbo::field(a, rules.groupRate, "group_rate");
        dbo::field(a, rules.minimumTickets, "minimum_tickets");
    }

private:
    long long eventId = -1;
    Pricing::DiscountRules rules;
};

DBO_EXTERN_TEMPLATES(EventDiscounts)

#endif // EVENTDISCOUNTS_H
