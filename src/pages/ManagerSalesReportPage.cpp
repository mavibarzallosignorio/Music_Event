#include "pages/ManagerSalesReportPage.h"

#include <Wt/WTable.h>
#include <Wt/WText.h>

#include "Event.h"
#include "MetsApp.h"
#include "SalesReport.h"
#include "TicketCart.h"
#include "pages/FormHelpers.h"

ManagerSalesReportPage::ManagerSalesReportPage()
{
    MetsApp* app = MetsApp::instance();
    dbo::Transaction transaction(app->session());

    addHeading(this, "Sales reports", "h3 mb-1");
    auto subtitle = addNew<Wt::WText>(
        "Ticket availability and recorded purchase totals for every event.");
    subtitle->addStyleClass("text-muted d-block mb-4");

    const std::vector<EventSalesReport> reports = SalesReport::generate(app->session());
    if (reports.empty()) {
        auto empty = addNew<Wt::WText>("There are no events to report yet.");
        empty->addStyleClass("alert alert-info");
        empty->setInline(false);
        return;
    }

    for (const EventSalesReport& report : reports) {
        if (!report.event)
            continue;

        auto card = addNew<Wt::WContainerWidget>();
        card->addStyleClass("card mb-4");
        auto body = card->addNew<Wt::WContainerWidget>();
        body->addStyleClass("card-body");

        auto title = body->addNew<Wt::WText>(
            Wt::WString::fromUTF8(report.event->getTitle()), Wt::TextFormat::Plain);
        title->addStyleClass("h5 card-title d-block mb-1");
        const std::string dateAndStatus =
            report.event->getEventDate().toString("dddd, MMMM d, yyyy").toUTF8() +
            " · " + report.event->getStatus();
        auto details = body->addNew<Wt::WText>(Wt::WString::fromUTF8(dateAndStatus),
                                                Wt::TextFormat::Plain);
        details->addStyleClass("text-muted d-block mb-3");

        auto summary = body->addNew<Wt::WText>(
            std::to_string(report.ticketsSold) + " tickets sold · " +
            std::to_string(report.ticketsAvailable) + " available · Recorded sales: " +
            formatMoney(report.totalSales));
        summary->addStyleClass("fw-semibold d-block mb-3");

        auto table = body->addNew<Wt::WTable>();
        table->addStyleClass("table table-sm align-middle mb-0");
        table->setHeaderCount(1);
        table->elementAt(0, 0)->addNew<Wt::WText>("Section");
        table->elementAt(0, 1)->addNew<Wt::WText>("Capacity");
        table->elementAt(0, 2)->addNew<Wt::WText>("Sold");
        table->elementAt(0, 3)->addNew<Wt::WText>("Available");
        table->elementAt(0, 4)->addNew<Wt::WText>("Recorded sales");

        int row = 1;
        for (const SectionSalesReport& section : report.sections) {
            table->elementAt(row, 0)->addNew<Wt::WText>(
                Wt::WString::fromUTF8(section.sectionName), Wt::TextFormat::Plain);
            table->elementAt(row, 1)->addNew<Wt::WText>(std::to_string(section.capacity));
            table->elementAt(row, 2)->addNew<Wt::WText>(std::to_string(section.ticketsSold));
            table->elementAt(row, 3)->addNew<Wt::WText>(std::to_string(section.ticketsAvailable));
            table->elementAt(row, 4)->addNew<Wt::WText>(formatMoney(section.recordedSales));
            ++row;
        }
    }
}
