#include "pages/PaymentPage.h"

#include <Wt/WPushButton.h>
#include <Wt/WTable.h>
#include <Wt/WText.h>

#include "Event.h"
#include "EventSection.h"
#include "MetsApp.h"
#include "Section.h"
#include "TicketCart.h"
#include "pages/FormHelpers.h"

PaymentPage::PaymentPage()
{
    MetsApp* app = MetsApp::instance();
    dbo::Transaction transaction(app->session());
    TicketCart& cart = app->cart();

    addHeading(this, "Payment", "h3 mb-4");

    dbo::ptr<Event> event;
    if (cart.eventId >= 0)
        event = app->session().find<Event>().where("id = ?").bind(cart.eventId).resultValue();

    // nothing picked yet (or the event got cancelled), so there's nothing to pay for
    if (cart.empty() || !event || !event->isUpcoming()) {
        auto empty = addNew<Wt::WText>("You haven't picked any tickets yet.");
        empty->addStyleClass("alert alert-info");
        empty->setInline(false);
        auto browse = addNew<Wt::WPushButton>("Browse events");
        browse->addStyleClass("btn-primary");
        browse->clicked().connect([] { MetsApp::instance()->go("/customer/events"); });
        return;
    }

    auto card = addNew<Wt::WContainerWidget>();
    card->addStyleClass("card mb-4");
    auto body = card->addNew<Wt::WContainerWidget>();
    body->addStyleClass("card-body");

    auto title = body->addNew<Wt::WText>(Wt::WString::fromUTF8(event->getTitle()), Wt::TextFormat::Plain);
    title->addStyleClass("h5 card-title d-block mb-0");
    auto when = body->addNew<Wt::WText>(
        Wt::WString::fromUTF8(event->getEventDate().toString("dddd, MMMM d, yyyy").toUTF8() + " at " +
                              event->getStartTime().toString("h:mm AP").toUTF8()),
        Wt::TextFormat::Plain);
    when->addStyleClass("text-muted d-block mb-3");

    // ---- the order summary ----
    auto table = body->addNew<Wt::WTable>();
    table->addStyleClass("table align-middle");
    table->setHeaderCount(1);
    table->elementAt(0, 0)->addNew<Wt::WText>("Section");
    table->elementAt(0, 1)->addNew<Wt::WText>("Tickets");
    table->elementAt(0, 2)->addNew<Wt::WText>("Price each");
    table->elementAt(0, 3)->addNew<Wt::WText>("Subtotal");

    int r = 1;
    int totalTickets = 0;
    double total = 0.0;
    for (const auto& item : cart.quantities) {
        if (item.second <= 0)
            continue;
        dbo::ptr<EventSection> eventSection =
            app->session().find<EventSection>().where("id = ?").bind(item.first).resultValue();
        if (!eventSection)
            continue;

        const double subtotal = item.second * eventSection->getPrice();
        table->elementAt(r, 0)->addNew<Wt::WText>(Wt::WString::fromUTF8(eventSection->getSection()->getName()),
                                                  Wt::TextFormat::Plain);
        table->elementAt(r, 1)->addNew<Wt::WText>(std::to_string(item.second));
        table->elementAt(r, 2)->addNew<Wt::WText>(formatMoney(eventSection->getPrice()));
        table->elementAt(r, 3)->addNew<Wt::WText>(formatMoney(subtotal));
        totalTickets += item.second;
        total += subtotal;
        r++;
    }

    auto totalLabel = table->elementAt(r, 0)->addNew<Wt::WText>("Total");
    totalLabel->addStyleClass("fw-bold");
    table->elementAt(r, 1)->addNew<Wt::WText>(std::to_string(totalTickets));
    auto totalAmount = table->elementAt(r, 3)->addNew<Wt::WText>(formatMoney(total));
    totalAmount->addStyleClass("fw-bold");

    // TODO (Teammate 3 and 4): take off the student / senior / group discounts here, then make
    // the Purchase and its Tickets when they click Confirm
    auto note = body->addNew<Wt::WText>("Student, senior and group discounts will be taken off here, "
                                        "and Confirm will finish the purchase. Both are coming soon.");
    note->addStyleClass("alert alert-secondary small mb-3");
    note->setInline(false);

    auto buttons = body->addNew<Wt::WContainerWidget>();
    buttons->addStyleClass("d-flex gap-2 justify-content-end flex-wrap");

    auto change = buttons->addNew<Wt::WPushButton>("Change my tickets");
    change->addStyleClass("btn-outline-secondary");
    change->clicked().connect([] {
        MetsApp* app = MetsApp::instance();
        app->cart().reopenEvent = true;   // so the events page opens this event again
        app->go("/customer/events");
    });

    auto confirm = buttons->addNew<Wt::WPushButton>("Confirm purchase");
    confirm->addStyleClass("btn-primary");
    confirm->disable();
}
