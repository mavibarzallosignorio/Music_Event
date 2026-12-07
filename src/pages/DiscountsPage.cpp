#include "pages/DiscountsPage.h"

#include <Wt/WComboBox.h>
#include <Wt/WDoubleSpinBox.h>
#include <Wt/WPushButton.h>
#include <Wt/WSpinBox.h>

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "DiscountStore.h"
#include "Event.h"
#include "EventSection.h"
#include "MetsApp.h"
#include "Section.h"
#include "Venue.h"
#include "pages/FormHelpers.h"

namespace {
    // Wt checks the input against the range set on each number field.
    int readNumber(Wt::WSpinBox* field)
    {
        if (field->validate() != Wt::ValidationState::Valid) {
            throw std::invalid_argument("Enter a whole number in the allowed range.");
        }
        return field->value();
    }

    // Convert dollars to cents, or a percent to hundredths of a percent.
    int readHundredths(Wt::WDoubleSpinBox* field)
    {
        if (field->validate() != Wt::ValidationState::Valid) {
            throw std::invalid_argument("Enter a number in the allowed range.");
        }
        double value = field->value() * 100;
        int rounded = static_cast<int>(std::round(value));
        if (std::fabs(value - rounded) > 1e-6) {
            throw std::invalid_argument("Use at most two decimal places.");
        }
        return rounded;
    }

    std::string money(Pricing::Cents cents)
    {
        std::ostringstream text;
        text << '$' << cents / 100 << '.' << std::setw(2) << std::setfill('0') << cents % 100;
        return text.str();
    }
}

DiscountsPage::DiscountsPage()
{
    addHeading(this, "Event discounts", "h3 mb-4");
    error_ = addErrorBox(this);
    success_ = addSuccessBox(this);
    events_ = addField<Wt::WComboBox>(this, "Event");
    events_->setObjectName("discount-event");
    MetsApp* app = MetsApp::instance();
    if (!app->currentManager()) {
        showMessage(error_, "Only managers can change discounts.");
        return;
    }

    // keep the IDs in the same order as the events in the list
    {
        dbo::Transaction transaction(app->session());
        auto events = app->session().find<Event>().orderBy("event_date, title").resultList();
        for (const dbo::ptr<Event>& event : events) {
            if (event->isUpcoming()) {
                eventIds_.push_back(event.id());
                events_->addItem(Wt::WString::fromUTF8(event->getTitle() + " (" +
                    event->getEventDate().toString("yyyy-MM-dd").toUTF8() + ")"));
            }
        }
    }
    if (eventIds_.empty()) {
        showMessage(error_, "There are no upcoming events.");
        return;
    }

    auto row = addNew<Wt::WContainerWidget>();
    row->addStyleClass("row g-4");

    // ---- form to set an event's discounts ----
    auto formCol = row->addNew<Wt::WContainerWidget>();
    formCol->addStyleClass("col-12 col-lg-6");
    auto formCard = formCol->addNew<Wt::WContainerWidget>();
    formCard->addStyleClass("card");
    auto form = formCard->addNew<Wt::WContainerWidget>();
    form->addStyleClass("card-body");
    auto formTitle = form->addNew<Wt::WText>("Discount rules");
    formTitle->addStyleClass("h5 card-title d-block");
    auto help = form->addNew<Wt::WText>("Enter 0 to turn a discount off. Rates can be from 0 to 99.99%.");
    help->addStyleClass("text-muted d-block mb-3");

    studentRate_ = addField<Wt::WDoubleSpinBox>(form, "Student discount (%)");
    studentRate_->setObjectName("student-rate");
    studentRate_->setRange(0, 99.99);
    studentRate_->setDecimals(2);
    seniorRate_ = addField<Wt::WDoubleSpinBox>(form, "Senior discount (%)");
    seniorRate_->setRange(0, 99.99);
    seniorRate_->setDecimals(2);
    groupRate_ = addField<Wt::WDoubleSpinBox>(form, "Group discount (%)");
    groupRate_->setRange(0, 99.99);
    groupRate_->setDecimals(2);
    minimumAge_ = addField<Wt::WSpinBox>(form, "Minimum senior age (1-120)");
    minimumAge_->setRange(1, 120);
    minimumTickets_ = addField<Wt::WSpinBox>(form, "Minimum group tickets (2 or more)");
    minimumTickets_->setRange(2, 1000000);
    auto saveButton = form->addNew<Wt::WPushButton>("Save discounts");
    saveButton->setObjectName("save-discounts");
    saveButton->addStyleClass("btn-primary");
    saveButton->clicked().connect(this, &DiscountsPage::saveDiscounts);

    // ---- sample order using the saved rules ----
    auto quoteCol = row->addNew<Wt::WContainerWidget>();
    quoteCol->addStyleClass("col-12 col-lg-6");
    auto quoteCard = quoteCol->addNew<Wt::WContainerWidget>();
    quoteCard->addStyleClass("card");
    auto quoteBody = quoteCard->addNew<Wt::WContainerWidget>();
    quoteBody->addStyleClass("card-body");
    auto quoteTitle = quoteBody->addNew<Wt::WText>("Sample quote");
    quoteTitle->addStyleClass("h5 card-title d-block");
    auto quoteHelp = quoteBody->addNew<Wt::WText>(
        "Uses saved rules. This does not buy tickets. Customers report eligibility; staff may check ID.");
    quoteHelp->addStyleClass("text-muted d-block mb-3");
    price_ = addField<Wt::WDoubleSpinBox>(quoteBody, "Price per ticket ($)");
    price_->setRange(0.01, 999999.99);
    price_->setDecimals(2);
    price_->setValue(50);
    quantity_ = addField<Wt::WSpinBox>(quoteBody, "Total tickets (1-1000)");
    quantity_->setRange(1, 1000);
    quantity_->setValue(5);
    students_ = addField<Wt::WSpinBox>(quoteBody, "Student tickets");
    students_->setObjectName("preview-students");
    students_->setRange(0, 1000);
    seniors_ = addField<Wt::WSpinBox>(quoteBody, "Senior tickets");
    seniors_->setRange(0, 1000);
    reportedAge_ = addField<Wt::WSpinBox>(quoteBody, "Age of sample seniors (1-120)");
    reportedAge_->setRange(1, 120);
    reportedAge_->setValue(65);
    auto previewButton = quoteBody->addNew<Wt::WPushButton>("Calculate sample quote");
    previewButton->setObjectName("preview-discounts");
    previewButton->addStyleClass("btn-outline-primary");
    previewButton->clicked().connect(this, &DiscountsPage::calculateQuote);
    result_ = quoteBody->addNew<Wt::WText>("", Wt::TextFormat::Plain);
    result_->setObjectName("discount-quote");
    result_->setInline(false);
    result_->addStyleClass("d-block mt-3");

    events_->changed().connect(this, &DiscountsPage::loadEvent);
    loadEvent();
}

long long DiscountsPage::getSelectedEventId() const
{
    if (!MetsApp::instance()->currentManager()) {
        throw std::invalid_argument("Only managers can change discounts.");
    }
    int index = events_->currentIndex();
    if (index < 0 || index >= static_cast<int>(eventIds_.size())) {
        throw std::invalid_argument("Choose an event.");
    }
    return eventIds_[index];
}

void DiscountsPage::loadEvent()
{
    error_->hide();
    success_->hide();
    result_->setText("");
    try {
        MetsApp* app = MetsApp::instance();
        dbo::Transaction transaction(app->session());
        Pricing::DiscountRules rules = DiscountStore::load(app->session(), getSelectedEventId());
        studentRate_->setValue(rules.studentRate / 100.0);
        seniorRate_->setValue(rules.seniorRate / 100.0);
        groupRate_->setValue(rules.groupRate / 100.0);
        minimumAge_->setValue(rules.minimumAge);
        minimumTickets_->setValue(rules.minimumTickets);
    } catch (const std::exception& error) {
        showMessage(error_, error.what());
    }
}

Pricing::DiscountRules DiscountsPage::getFormRules() const
{
    Pricing::DiscountRules rules;
    rules.studentRate = readHundredths(studentRate_);
    rules.seniorRate = readHundredths(seniorRate_);
    rules.groupRate = readHundredths(groupRate_);
    rules.minimumAge = readNumber(minimumAge_);
    rules.minimumTickets = readNumber(minimumTickets_);
    rules.validate();
    return rules;
}

void DiscountsPage::saveDiscounts()
{
    error_->hide();
    success_->hide();
    result_->setText("");
    try {
        Pricing::DiscountRules rules = getFormRules();
        MetsApp* app = MetsApp::instance();
        dbo::Transaction transaction(app->session());
        DiscountStore::save(app->session(), getSelectedEventId(), rules);
        transaction.commit();
        showMessage(success_, "Discounts saved for the selected event.");
    } catch (const std::exception& error) {
        showMessage(error_, error.what());
    }
}

void DiscountsPage::calculateQuote()
{
    error_->hide();
    success_->hide();
    result_->setText("");
    try {
        int count = readNumber(quantity_);
        int studentCount = readNumber(students_);
        int seniorCount = readNumber(seniors_);
        int age = readNumber(reportedAge_);
        int price = readHundredths(price_);
        if (studentCount + seniorCount > count) {
            throw std::invalid_argument("Student and senior tickets cannot exceed the total.");
        }

        // Give each ticket one personal discount, or none.
        std::vector<Pricing::TicketSelection> tickets;
        for (int i = 0; i < count; ++i) {
            Pricing::TicketSelection ticket;
            ticket.basePrice = price;
            if (i < studentCount) {
                ticket.personalDiscount = Pricing::PersonalDiscount::Student;
            } else if (i < studentCount + seniorCount) {
                ticket.personalDiscount = Pricing::PersonalDiscount::Senior;
                ticket.reportedAge = age;
            }
            tickets.push_back(ticket);
        }

        MetsApp* app = MetsApp::instance();
        dbo::Transaction transaction(app->session());
        Pricing::DiscountRules rules = DiscountStore::load(app->session(), getSelectedEventId());
        Pricing::OrderQuote quote = Pricing::quoteOrder(tickets, rules);
        result_->setText(Wt::WString::fromUTF8(
            "Base: " + money(quote.baseSubtotal) +
            "; Personal savings: " + money(quote.baseSubtotal - quote.afterPersonal) +
            "; Group savings: " + money(quote.groupSavings) +
            "; Total: " + money(quote.total)));
    } catch (const std::exception& error) {
        showMessage(error_, error.what());
    }
}


