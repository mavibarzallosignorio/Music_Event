#include "pages/PaymentPage.h"

#include <exception>
#include <string>

#include <Wt/WLineEdit.h>
#include <Wt/WPasswordEdit.h>
#include <Wt/WPushButton.h>
#include <Wt/WTable.h>
#include <Wt/WText.h>

#include "Customer.h"
#include "Event.h"
#include "EventSection.h"
#include "MetsApp.h"
#include "Purchase.h"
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

    auto note = body->addNew<Wt::WText>(
        "Demo only: use mock card details, never real payment information. The form only checks "
        "that fields are filled; card details are not saved or charged. discounts coming soon");
    note->addStyleClass("alert alert-secondary small mb-3");
    note->setInline(false);

    auto cardholder = addField<Wt::WLineEdit>(body, "Name on card");
    cardholder_ = cardholder;
    cardholder_->setPlaceholderText("Example: Casey Customer");
    cardholder_->setMaxLength(80);
    cardholder_->setAutoComplete(Wt::AutoCompleteMode::Off);

    auto cardNumber = addField<Wt::WLineEdit>(body, "Mock card number");
    cardNumber_ = cardNumber;
    cardNumber_->setPlaceholderText("Enter any mock number");
    cardNumber_->setMaxLength(23);
    cardNumber_->setAutoComplete(Wt::AutoCompleteMode::Off);

    auto paymentDetails = body->addNew<Wt::WContainerWidget>();
    paymentDetails->addStyleClass("row");
    auto expiryColumn = paymentDetails->addNew<Wt::WContainerWidget>();
    expiryColumn->addStyleClass("col-6");
    auto expiry = addField<Wt::WLineEdit>(expiryColumn, "Expiry date");
    cardExpiry_ = expiry;
    cardExpiry_->setPlaceholderText("MM/YY");
    cardExpiry_->setMaxLength(5);
    cardExpiry_->setAutoComplete(Wt::AutoCompleteMode::Off);

    auto codeColumn = paymentDetails->addNew<Wt::WContainerWidget>();
    codeColumn->addStyleClass("col-6");
    auto securityCode = addField<Wt::WPasswordEdit>(codeColumn, "Security code");
    cardSecurityCode_ = securityCode;
    cardSecurityCode_->setPlaceholderText("Mock code");
    cardSecurityCode_->setMaxLength(4);
    cardSecurityCode_->setAutoComplete(Wt::AutoCompleteMode::Off);

    error_ = addErrorBox(body);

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
    confirm->clicked().connect(this, &PaymentPage::confirmPurchase);
}

void PaymentPage::confirmPurchase()
{
    MetsApp* app = MetsApp::instance();
    dbo::ptr<Customer> customer = app->currentCustomer();
    if (!customer) {
        showMessage(error_, "Please log in with a customer account to complete a purchase.");
        return;
    }
    if (trim(cardholder_->text().toUTF8()).empty() ||
        trim(cardNumber_->text().toUTF8()).empty() ||
        trim(cardExpiry_->text().toUTF8()).empty() ||
        trim(cardSecurityCode_->text().toUTF8()).empty()) {
        showMessage(error_, "Fill in all the mock payment fields to continue.");
        return;
    }

    cardholder_->setText("");
    cardNumber_->setText("");
    cardExpiry_->setText("");
    cardSecurityCode_->setText("");

    try {
        dbo::Transaction transaction(app->session());
        dbo::ptr<Event> event =
            app->session().find<Event>().where("id = ?").bind(app->cart().eventId).resultValue();
        std::string error;
        dbo::ptr<Purchase> purchase =
            customer.modify()->purchaseTickets(event, app->cart().quantities, error);
        if (!purchase) {
            showMessage(error_, error);
            return;
        }
        transaction.commit();
    } catch (const std::exception& e) {
        showMessage(error_, std::string("The purchase could not be saved: ") + e.what());
        return;
    }

    app->cart().clear();
    app->go("/customer/purchases");
}
