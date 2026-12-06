#include "Ticket.h"

#include "Purchase.h"

DBO_INSTANTIATE_TEMPLATES(Ticket)

Ticket::Ticket() = default;

Ticket::Ticket(long long eventSectionId, const std::string& sectionName, double pricePaid)
    : eventSectionId(eventSectionId), sectionName(sectionName), pricePaid(pricePaid) {}

long long Ticket::getId() const { return id(); }

long long Ticket::getEventSectionId() const { return eventSectionId; }

const std::string& Ticket::getSectionName() const { return sectionName; }

double Ticket::getPricePaid() const { return pricePaid; }

dbo::ptr<Purchase> Ticket::getPurchase() const { return purchase; }

void Ticket::setPurchase(dbo::ptr<Purchase> newPurchase) { purchase = newPurchase; }
