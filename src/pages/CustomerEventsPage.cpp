#include "pages/CustomerEventsPage.h"

#include <algorithm>
#include <limits>

#include <Wt/WPushButton.h>
#include <Wt/WText.h>

#include "Event.h"
#include "EventSection.h"
#include "MetsApp.h"
#include "TicketCart.h"
#include "pages/EventTicketsView.h"
#include "pages/FormHelpers.h"

CustomerEventsPage::CustomerEventsPage()
{
    TicketCart& cart = MetsApp::instance()->cart();

    // coming back from the payment page with "Change my tickets", so open their event again
    if (cart.reopenEvent && cart.eventId >= 0) {
        cart.reopenEvent = false;
        showEvent(cart.eventId);
    } else {
        showList();
    }
}

void CustomerEventsPage::showList()
{
    MetsApp* app = MetsApp::instance();
    dbo::Transaction transaction(app->session());

    clear();
    addHeading(this, "Upcoming events", "h3 mb-1");
    auto sub = addNew<Wt::WText>("Pick an event to see the seats, prices and how many tickets are left.");
    sub->addStyleClass("text-muted d-block mb-4");

    auto events = app->session().find<Event>()
                      .where("status = ?").bind(Event::STATUS_SCHEDULED)
                      .orderBy("event_date, start_time")
                      .resultList();

    auto grid = addNew<Wt::WContainerWidget>();
    grid->addStyleClass("row g-3");

    int shown = 0;
    for (const dbo::ptr<Event>& event : events) {
        if (!event->isUpcoming())
            continue;   // it already happened

        // the cheapest price and how many seats are left in total, so the card can show them
        double cheapest = std::numeric_limits<double>::max();
        int seatsLeft = 0;
        for (const dbo::ptr<EventSection>& eventSection : event->getEventSections()) {
            if (eventSection->getPrice() > 0)
                cheapest = std::min(cheapest, eventSection->getPrice());
            seatsLeft += eventSection->getAvailable();
        }

        auto col = grid->addNew<Wt::WContainerWidget>();
        col->addStyleClass("col-12 col-md-6");
        auto card = col->addNew<Wt::WContainerWidget>();
        card->addStyleClass("card h-100 menu-card");
        auto body = card->addNew<Wt::WContainerWidget>();
        body->addStyleClass("card-body d-flex flex-column");

        auto title = body->addNew<Wt::WText>(Wt::WString::fromUTF8(event->getTitle()), Wt::TextFormat::Plain);
        title->addStyleClass("h5 card-title");
        title->setInline(false);

        auto performer = body->addNew<Wt::WText>(Wt::WString::fromUTF8(event->getPerformer()),
                                                 Wt::TextFormat::Plain);
        performer->addStyleClass("text-muted");
        performer->setInline(false);

        const std::string when = event->getEventDate().toString("dddd, MMMM d, yyyy").toUTF8() + " at " +
                                 event->getStartTime().toString("h:mm AP").toUTF8();
        auto whenText = body->addNew<Wt::WText>(Wt::WString::fromUTF8(when), Wt::TextFormat::Plain);
        whenText->setInline(false);

        std::string info = seatsLeft > 0 ? std::to_string(seatsLeft) + " seats left" : "Sold out";
        if (cheapest != std::numeric_limits<double>::max())
            info = "From " + formatMoney(cheapest) + " · " + info;
        auto infoText = body->addNew<Wt::WText>(Wt::WString::fromUTF8(info), Wt::TextFormat::Plain);
        infoText->addStyleClass("fw-semibold mt-2 flex-grow-1");
        infoText->setInline(false);

        auto open = body->addNew<Wt::WPushButton>("Get tickets");
        open->addStyleClass("btn-primary mt-3 align-self-start");
        const long long eventId = event.id();
        open->clicked().connect([this, eventId] { showEvent(eventId); });
        shown++;
    }

    if (shown == 0) {
        grid->hide();
        auto none = addNew<Wt::WText>("There aren't any upcoming events right now, check back soon!");
        none->addStyleClass("alert alert-info");
        none->setInline(false);
    }
}

void CustomerEventsPage::showEvent(long long eventId)
{
    clear();
    addNew<EventTicketsView>(eventId, [this] { showList(); });
}
