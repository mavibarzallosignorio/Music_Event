#include "EventDiscounts.h"

DBO_INSTANTIATE_TEMPLATES(EventDiscounts)

EventDiscounts::EventDiscounts() = default;

EventDiscounts::EventDiscounts(long long eventId, const Pricing::DiscountRules& rules)
    : eventId(eventId), rules(rules) {
    rules.validate();
}

long long EventDiscounts::getEventId() const {
    return eventId;
}

const Pricing::DiscountRules& EventDiscounts::getRules() const {
    return rules;
}

void EventDiscounts::setRules(const Pricing::DiscountRules& newRules) {
    newRules.validate();
    rules = newRules;
}
