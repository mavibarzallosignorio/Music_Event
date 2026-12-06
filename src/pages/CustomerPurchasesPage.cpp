#include "pages/CustomerPurchasesPage.h"

#include <Wt/WPushButton.h>
#include <Wt/WTable.h>
#include <Wt/WText.h>

#include "Customer.h"
#include "MetsApp.h"
#include "Purchase.h"
#include "Ticket.h"
#include "TicketCart.h"
#include "pages/FormHelpers.h"

CustomerPurchasesPage::CustomerPurchasesPage()
{
    MetsApp* app = MetsApp::instance();
    dbo::Transaction transaction(app->session());

    addHeading(this, "My purchases", "h3 mb-1");
    auto subtitle = addNew<Wt::WText>("Your completed purchases, newest first.");
    subtitle->addStyleClass("text-muted d-block mb-4");

    dbo::ptr<Customer> customer = app->currentCustomer();
    if (!customer) {
        auto error = addNew<Wt::WText>("Please log in with a customer account to see purchases.");
        error->addStyleClass("alert alert-warning");
        error->setInline(false);
        return;
    }

    const std::vector<dbo::ptr<Purchase>> purchases = customer->viewPurchases();
    if (purchases.empty()) {
        auto empty = addNew<Wt::WText>("You haven't made any purchases yet.");
        empty->addStyleClass("alert alert-info");
        empty->setInline(false);
        auto browse = addNew<Wt::WPushButton>("Browse events");
        browse->addStyleClass("btn-primary");
        browse->clicked().connect([] { MetsApp::instance()->go("/customer/events"); });
        return;
    }

    for (const dbo::ptr<Purchase>& purchase : purchases) {
        auto card = addNew<Wt::WContainerWidget>();
        card->addStyleClass("card mb-3");
        auto body = card->addNew<Wt::WContainerWidget>();
        body->addStyleClass("card-body");

        auto title = body->addNew<Wt::WText>(Wt::WString::fromUTF8(purchase->getEventTitle()),
                                             Wt::TextFormat::Plain);
        title->addStyleClass("h5 card-title d-block mb-1");
        const std::string details =
            purchase->getEventDate().toString("dddd, MMMM d, yyyy").toUTF8() +
            " · Purchased " + purchase->getPurchasedAt().toString("MMM d, yyyy h:mm AP").toUTF8();
        auto when = body->addNew<Wt::WText>(Wt::WString::fromUTF8(details), Wt::TextFormat::Plain);
        when->addStyleClass("text-muted d-block mb-3");

        auto table = body->addNew<Wt::WTable>();
        table->addStyleClass("table table-sm align-middle");
        table->setHeaderCount(1);
        table->elementAt(0, 0)->addNew<Wt::WText>("Section");
        table->elementAt(0, 1)->addNew<Wt::WText>("Ticket price");

        int row = 1;
        for (const dbo::ptr<Ticket>& ticket : purchase->getTickets()) {
            table->elementAt(row, 0)->addNew<Wt::WText>(
                Wt::WString::fromUTF8(ticket->getSectionName()), Wt::TextFormat::Plain);
            table->elementAt(row, 1)->addNew<Wt::WText>(formatMoney(ticket->getPricePaid()));
            ++row;
        }

        auto total = body->addNew<Wt::WText>("Total: " + formatMoney(purchase->getTotal()));
        total->addStyleClass("fw-bold");
    }
}
