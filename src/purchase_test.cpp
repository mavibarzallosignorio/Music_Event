#include <chrono>
#include <filesystem>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>

#include <Wt/Dbo/Dbo.h>
#include <Wt/Dbo/backend/Sqlite3.h>

#include "Customer.h"
#include "Database.h"
#include "Event.h"
#include "EventSection.h"
#include "Purchase.h"
#include "SalesReport.h"
#include "Ticket.h"
#include "Venue.h"

namespace dbo = Wt::Dbo;

namespace {

void require(bool condition, const std::string& message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void runPurchaseTest(const std::filesystem::path& databaseFile)
{
    dbo::Session session;
    session.setConnection(std::make_unique<dbo::backend::Sqlite3>(databaseFile.string()));
    Database::mapClasses(session);
    session.createTables();

    dbo::Transaction transaction(session);
    dbo::ptr<Venue> venue = session.add(std::make_unique<Venue>("Test Venue", "Test City"));
    dbo::ptr<Section> section = venue.modify()->addSection("A", 5);
    dbo::ptr<Customer> customer =
        session.add(std::make_unique<Customer>("Test Customer", "test@example.com",
                                               Wt::WDate(2000, 1, 1)));
    dbo::ptr<Event> event = session.add(std::make_unique<Event>(
        "Test Concert", "Test Performer", Wt::WDate::currentServerDate().addDays(1),
        Wt::WTime(19, 0), Wt::WTime(21, 0)));
    require(venue.modify()->hostEvent(event), "Expected event to be scheduled");

    dbo::ptr<EventSection> eventSection = event->getEventSection(section);
    require(eventSection.modify()->setPrice(12.50), "Expected ticket price to be accepted");

    std::string error;
    dbo::ptr<Purchase> purchase =
        customer.modify()->purchaseTickets(event, {{eventSection.id(), 2}}, error);
    require(static_cast<bool>(purchase), "Expected purchase to be recorded: " + error);
    require(error.empty(), "Successful purchase returned an error");
    require(purchase->getTotal() == 25.00, "Purchase total should be $25.00");
    require(purchase->getTickets().size() == 2, "Purchase should contain two tickets");
    require(eventSection->getSold() == 2 && eventSection->getAvailable() == 3,
            "Purchase should reserve two seats");
    require(customer->viewPurchases().size() == 1, "Customer history should contain the purchase");

    const std::vector<EventSalesReport> reports = SalesReport::generate(session);
    require(reports.size() == 1, "Expected one event sales report");
    require(reports[0].ticketsSold == 2 && reports[0].ticketsAvailable == 3,
            "Sales report should show updated inventory");
    require(reports[0].totalSales == 25.00, "Sales report should include purchase revenue");
    require(reports[0].sections.size() == 1 &&
                reports[0].sections[0].recordedSales == 25.00,
            "Section report should include ticket revenue");

    dbo::ptr<Purchase> rejected =
        customer.modify()->purchaseTickets(event, {{eventSection.id(), 4}}, error);
    require(!rejected && !error.empty(), "An over-capacity purchase should be rejected");
    require(eventSection->getSold() == 2, "A rejected purchase must not reserve seats");
    require(customer->viewPurchases().size() == 1,
            "A rejected purchase must not appear in customer history");

    transaction.commit();
}

} // namespace

int main()
{
    const auto id = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path databaseFile =
        std::filesystem::temp_directory_path() / ("mets_purchase_test_" + std::to_string(id) + ".db");
    try {
        runPurchaseTest(databaseFile);
        std::filesystem::remove(databaseFile);
        std::cout << "Purchase, inventory, customer history, and sales report checks passed.\n";
    } catch (const std::exception& e) {
        std::filesystem::remove(databaseFile);
        std::cerr << "Purchase test failed: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
