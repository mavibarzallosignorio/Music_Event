#include "pages/EventTicketsView.h"

#include <algorithm>
#include <cctype>

#include <Wt/WPushButton.h>
#include <Wt/WSpinBox.h>
#include <Wt/WTable.h>
#include <Wt/WText.h>

#include "Event.h"
#include "EventSection.h"
#include "MetsApp.h"
#include "Section.h"
#include "TicketCart.h"
#include "Venue.h"
#include "pages/FormHelpers.h"
#include "pages/SeatMap.h"

namespace {

// true if the section's name has "VIP" in it (any capitalization)
bool isVip(const std::string& name)
{
    std::string upper = name;
    std::transform(upper.begin(), upper.end(), upper.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return upper.find("VIP") != std::string::npos;
}

// a little colored circle, the same color as the section's dots on the map
std::string swatch(const Wt::WColor& color)
{
    return "<span class='section-swatch' style='background:" + color.cssText(false) + "'></span>";
}

} // namespace

EventTicketsView::EventTicketsView(long long eventId, std::function<void()> onBack)
    : eventId_(eventId)
{
    MetsApp* app = MetsApp::instance();
    dbo::Transaction transaction(app->session());

    auto back = addNew<Wt::WPushButton>("← All events");
    back->addStyleClass("btn-link px-0 mb-3");
    back->clicked().connect([onBack] { onBack(); });

    dbo::ptr<Event> event = app->session().find<Event>().where("id = ?").bind(eventId).resultValue();
    if (!event || !event->isUpcoming()) {
        auto missing = addNew<Wt::WText>("Sorry, tickets for this event aren't available anymore.");
        missing->addStyleClass("alert alert-warning");
        missing->setInline(false);
        return;
    }

    // ================= 1. the event info =================
    auto infoCard = addNew<Wt::WContainerWidget>();
    infoCard->addStyleClass("card mb-4");
    auto info = infoCard->addNew<Wt::WContainerWidget>();
    info->addStyleClass("card-body");

    addHeading(info, event->getTitle(), "h2 mb-1");
    auto performer = info->addNew<Wt::WText>(Wt::WString::fromUTF8(event->getPerformer()), Wt::TextFormat::Plain);
    performer->addStyleClass("h5 text-muted d-block");

    std::string when = event->getEventDate().toString("dddd, MMMM d, yyyy").toUTF8() + " · " +
                       event->getStartTime().toString("h:mm AP").toUTF8() + " to " +
                       event->getEndTime().toString("h:mm AP").toUTF8();
    if (event->getVenue())
        when += " · " + event->getVenue()->getName();
    auto whenText = info->addNew<Wt::WText>(Wt::WString::fromUTF8(when), Wt::TextFormat::Plain);
    whenText->addStyleClass("d-block");

    if (!event->getDescription().empty()) {
        auto description = info->addNew<Wt::WText>(Wt::WString::fromUTF8(event->getDescription()),
                                                   Wt::TextFormat::Plain);
        description->addStyleClass("d-block mt-3");
    }

    // the sections in the order we draw them: VIP first since it's closest to the stage, and
    // then the rest in the order the venue administrator made them (A, B, C...)
    std::vector<dbo::ptr<EventSection>> sections = event->getEventSections();
    std::stable_sort(sections.begin(), sections.end(),
                     [](const dbo::ptr<EventSection>& a, const dbo::ptr<EventSection>& b) {
                         bool aVip = isVip(a->getSection()->getName());
                         bool bVip = isVip(b->getSection()->getName());
                         if (aVip != bVip)
                             return aVip;
                         return a->getSection().id() < b->getSection().id();
                     });

    TicketCart& cart = app->cart();

    // ================= 2. the seat map and the legend =================
    std::vector<SeatMapSection> mapSections;
    int totalCapacity = 0;
    for (std::size_t i = 0; i < sections.size(); i++) {
        SeatMapSection mapSection;
        mapSection.name = sections[i]->getSection()->getName();
        mapSection.capacity = sections[i]->getSection()->getCapacity();
        mapSection.sold = sections[i]->getSold();
        mapSection.chosen = cart.get(eventId_, sections[i].id());
        mapSection.color = SeatMap::colorFor(i);
        mapSections.push_back(mapSection);
        totalCapacity += mapSection.capacity;
    }

    auto mapRow = addNew<Wt::WContainerWidget>();
    mapRow->addStyleClass("row g-4 mb-4");

    auto mapCol = mapRow->addNew<Wt::WContainerWidget>();
    mapCol->addStyleClass("col-12 col-xl-9");
    auto mapCard = mapCol->addNew<Wt::WContainerWidget>();
    mapCard->addStyleClass("card h-100");
    auto mapBody = mapCard->addNew<Wt::WContainerWidget>();
    mapBody->addStyleClass("card-body seat-map-box");
    seatMap_ = mapBody->addNew<SeatMap>(mapSections);

    auto legendCol = mapRow->addNew<Wt::WContainerWidget>();
    legendCol->addStyleClass("col-12 col-xl-3");
    auto legendCard = legendCol->addNew<Wt::WContainerWidget>();
    legendCard->addStyleClass("card h-100");
    auto legend = legendCard->addNew<Wt::WContainerWidget>();
    legend->addStyleClass("card-body");
    auto legendTitle = legend->addNew<Wt::WText>("Seating sections");
    legendTitle->addStyleClass("h5 card-title d-block mb-3");

    for (std::size_t i = 0; i < mapSections.size(); i++) {
        auto line = legend->addNew<Wt::WContainerWidget>();
        line->addStyleClass("mb-2");
        line->addNew<Wt::WText>(swatch(mapSections[i].color));
        auto name = line->addNew<Wt::WText>(Wt::WString::fromUTF8(mapSections[i].name), Wt::TextFormat::Plain);
        name->addStyleClass("fw-bold");
        line->addNew<Wt::WText>(" (" + std::to_string(mapSections[i].capacity) + " seats)");
    }
    auto totalLine = legend->addNew<Wt::WText>("Total capacity: " + std::to_string(totalCapacity) + " seats");
    totalLine->addStyleClass("d-block fw-bold border-top pt-2 mt-2");

    auto key = legend->addNew<Wt::WText>(swatch(Wt::WColor(205, 205, 205)) + "Sold<br/>" +
                                         swatch(Wt::WColor(45, 45, 45)) + "Your tickets");
    key->addStyleClass("d-block small text-muted mt-3");
    if (seatMap_->getSeatsPerDot() > 1) {
        auto note = legend->addNew<Wt::WText>("Each dot is " + std::to_string(seatMap_->getSeatsPerDot()) +
                                              " seats.");
        note->addStyleClass("d-block small text-muted mt-1");
    }

    // ================= 3. the list of sections =================
    auto ticketCard = addNew<Wt::WContainerWidget>();
    ticketCard->addStyleClass("card mb-4");
    auto tickets = ticketCard->addNew<Wt::WContainerWidget>();
    tickets->addStyleClass("card-body");
    auto ticketTitle = tickets->addNew<Wt::WText>("Choose your tickets");
    ticketTitle->addStyleClass("h5 card-title d-block");
    auto hint = tickets->addNew<Wt::WText>("You can pick tickets from as many sections as you want. "
                                           "Student, senior and group discounts get taken off on the "
                                           "payment page.");
    hint->addStyleClass("text-muted small d-block mb-3");

    auto table = tickets->addNew<Wt::WTable>();
    table->addStyleClass("table align-middle mb-0");
    table->setHeaderCount(1);
    table->elementAt(0, 0)->addNew<Wt::WText>("Section");
    table->elementAt(0, 1)->addNew<Wt::WText>("Price");
    table->elementAt(0, 2)->addNew<Wt::WText>("Seats available");
    table->elementAt(0, 3)->addNew<Wt::WText>("Number of tickets");

    for (std::size_t i = 0; i < sections.size(); i++) {
        const dbo::ptr<EventSection>& eventSection = sections[i];
        const int r = static_cast<int>(i) + 1;

        SectionRow row;
        row.eventSectionId = eventSection.id();
        row.name = eventSection->getSection()->getName();
        row.price = eventSection->getPrice();
        row.available = eventSection->getAvailable();

        table->elementAt(r, 0)->addNew<Wt::WText>(swatch(SeatMap::colorFor(i)));
        auto name = table->elementAt(r, 0)->addNew<Wt::WText>(Wt::WString::fromUTF8(row.name), Wt::TextFormat::Plain);
        name->addStyleClass("fw-bold");

        // a price of $0.00 means the manager didn't set it yet, so it can't be sold (SRS 3.8)
        const bool forSale = row.price > 0 && row.available > 0;
        table->elementAt(r, 1)->addNew<Wt::WText>(row.price > 0 ? formatMoney(row.price) : "Not set yet");

        if (row.available > 0) {
            table->elementAt(r, 2)->addNew<Wt::WText>(std::to_string(row.available) + " seats available");
        } else {
            auto soldOut = table->elementAt(r, 2)->addNew<Wt::WText>("Sold out");
            soldOut->addStyleClass("badge text-bg-danger");
        }

        // the box only lets them pick between 0 and however many seats are left
        auto quantity = table->elementAt(r, 3)->addNew<Wt::WSpinBox>();
        quantity->setRange(0, forSale ? row.available : 0);
        quantity->setValue(forSale ? std::min(cart.get(eventId_, row.eventSectionId), row.available) : 0);
        quantity->setWidth(110);
        if (!forSale)
            quantity->disable();
        quantity->valueChanged().connect([this, i] { quantityChanged(i); });
        row.quantity = quantity;

        rows_.push_back(row);
    }

    // ================= 4. the total and the payment button =================
    error_ = addErrorBox(this);

    auto checkout = addNew<Wt::WContainerWidget>();
    checkout->addStyleClass("d-flex justify-content-end align-items-center gap-3 flex-wrap");
    total_ = checkout->addNew<Wt::WText>();
    total_->addStyleClass("fs-5 fw-bold");
    total_->setTextFormat(Wt::TextFormat::Plain);

    auto pay = checkout->addNew<Wt::WPushButton>("Continue to payment");
    pay->addStyleClass("btn-primary btn-lg");
    pay->clicked().connect(this, &EventTicketsView::continueToPayment);

    updateTotal();
}

void EventTicketsView::quantityChanged(std::size_t index)
{
    if (index >= rows_.size())
        return;
    SectionRow& row = rows_[index];

    // if they typed something too big or negative we only count what's allowed
    const int allowed = std::max(0, std::min(row.quantity->value(), row.available));

    seatMap_->setChosen(index, allowed);
    MetsApp::instance()->cart().set(eventId_, row.eventSectionId, allowed);

    error_->hide();
    updateTotal();
}

void EventTicketsView::updateTotal()
{
    int tickets = 0;
    double total = 0.0;
    for (const SectionRow& row : rows_) {
        const int quantity = std::max(0, std::min(row.quantity->value(), row.available));
        tickets += quantity;
        total += quantity * row.price;
    }

    if (tickets == 0)
        total_->setText("No tickets picked yet");
    else
        total_->setText(std::to_string(tickets) + (tickets == 1 ? " ticket: " : " tickets: ") +
                        formatMoney(total));
}

void EventTicketsView::continueToPayment()
{
    MetsApp* app = MetsApp::instance();

    // only customers can buy tickets (SRS 2.4), the route already checks this but just in case
    if (!app->currentCustomer()) {
        showMessage(error_, "Please log in with a customer account to buy tickets.");
        return;
    }

    int tickets = 0;
    for (const SectionRow& row : rows_) {
        if (row.quantity->validate() != Wt::ValidationState::Valid) {
            showMessage(error_, "Section " + row.name + " only has " + std::to_string(row.available) +
                                " seats left, please pick a number from 0 to " +
                                std::to_string(row.available) + ".");
            return;
        }
        tickets += row.quantity->value();
    }

    if (tickets == 0) {
        showMessage(error_, "Please pick at least one ticket before going to payment.");
        return;
    }

    // save every section one more time so the cart matches exactly what's on the screen
    for (const SectionRow& row : rows_)
        app->cart().set(eventId_, row.eventSectionId, row.quantity->value());

    app->go("/customer/payment");
}
