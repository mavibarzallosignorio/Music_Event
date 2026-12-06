#include "Customer.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>

#include "Event.h"
#include "EventSection.h"
#include "Purchase.h"
#include "Section.h"
#include "Ticket.h"

DBO_INSTANTIATE_TEMPLATES(Customer)

Customer::Customer() = default;

Customer::Customer(const std::string& name, const std::string& email, const Wt::WDate& dateOfBirth)
    : User(name, email), dateOfBirth(dateOfBirth)
{
}

const Wt::WDate& Customer::getDateOfBirth() const { return dateOfBirth; }

int Customer::getAge() const
{
    if (!dateOfBirth.isValid())
        return 0;

    const Wt::WDate today = Wt::WDate::currentServerDate();
    int age = today.year() - dateOfBirth.year();
    // if their birthday hasn't happened yet this year, they're one year younger
    if (today.month() < dateOfBirth.month()
        || (today.month() == dateOfBirth.month() && today.day() < dateOfBirth.day()))
        --age;
    return std::max(age, 0);
}

dbo::ptr<Purchase> Customer::purchaseTickets(dbo::ptr<Event> event,
                                              const std::map<long long, int>& quantities,
                                              std::string& error)
{
    error.clear();
    if (!event || !event->isUpcoming()) {
        error = "Tickets for that event are no longer available.";
        return {};
    }

    std::vector<std::pair<dbo::ptr<EventSection>, int>> selected;
    double total = 0.0;
    for (const auto& [eventSectionId, quantity] : quantities) {
        if (quantity < 0) {
            error = "Ticket quantities cannot be negative.";
            return {};
        }
        if (quantity == 0)
            continue;

        dbo::ptr<EventSection> eventSection =
            session()->find<EventSection>().where("id = ?").bind(eventSectionId).resultValue();
        if (!eventSection || eventSection->getEvent() != event) {
            error = "One of the selected ticket sections is no longer available.";
            return {};
        }
        if (!eventSection->getSection() || eventSection->getPrice() <= 0.0) {
            error = "One of the selected sections is not currently for sale.";
            return {};
        }
        if (quantity > eventSection->getAvailable()) {
            error = "There are no longer enough seats available in section " +
                    eventSection->getSection()->getName() + ".";
            return {};
        }

        total += quantity * eventSection->getPrice();
        selected.emplace_back(eventSection, quantity);
    }

    if (selected.empty()) {
        error = "Select at least one ticket before confirming your purchase.";
        return {};
    }

    std::vector<std::pair<dbo::ptr<EventSection>, int>> reserved;
    for (const auto& [eventSection, quantity] : selected) {
        if (!eventSection.modify()->reserve(quantity)) {
            for (const auto& item : reserved)
                item.first.modify()->release(item.second);
            error = "Seats in section " + eventSection->getSection()->getName() +
                    " were just purchased by someone else. Please review your tickets.";
            return {};
        }
        reserved.emplace_back(eventSection, quantity);
    }

    total = std::round(total * 100.0) / 100.0;
    dbo::ptr<Purchase> purchase =
        session()->add(std::make_unique<Purchase>(self(), event, total));

    for (const auto& [eventSection, quantity] : selected) {
        for (int i = 0; i < quantity; ++i) {
            dbo::ptr<Ticket> ticket = session()->add(std::make_unique<Ticket>(
                eventSection.id(), eventSection->getSection()->getName(), eventSection->getPrice()));
            ticket.modify()->setPurchase(purchase);
        }
    }

    return purchase;
}

std::vector<dbo::ptr<Purchase>> Customer::viewPurchases() const
{
    const auto purchases = session()->find<Purchase>()
                               .where("customer_id = ?").bind(id())
                               .orderBy("purchased_at DESC, id DESC")
                               .resultList();
    return std::vector<dbo::ptr<Purchase>>(purchases.begin(), purchases.end());
}

std::string Customer::getRole() const { return ROLE_CUSTOMER; }

std::string Customer::getUserId() const { return "C" + std::to_string(id()); }
