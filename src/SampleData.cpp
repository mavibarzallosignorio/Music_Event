/**
 * Demo data that gets added the first time the app runs (when there is no mets.db yet).
 * Delete mets.db to start over with this data.
 *
 * @author (your name here)
 */
#include "Database.h"

#include <map>

#include "Customer.h"
#include "Event.h"
#include "EventSection.h"
#include "Manager.h"
#include "Section.h"
#include "Venue.h"
#include "VenueAdministrator.h"

void Database::addSampleData(dbo::Session& session)
{
    // the venue and its seating sections, same as our venue drawing: VIP up front, then
    // A B C, then D E F, and G across the back (640 seats in total)
    dbo::ptr<Venue> venue = session.add(std::make_unique<Venue>("Main Street Music Hall", "Florence, AL"));
    venue.modify()->addSection("VIP", 80);
    venue.modify()->addSection("A", 70);
    venue.modify()->addSection("B", 70);
    venue.modify()->addSection("C", 70);
    venue.modify()->addSection("D", 90);
    venue.modify()->addSection("E", 90);
    venue.modify()->addSection("F", 90);
    venue.modify()->addSection("G", 150);

    // one demo account for each role
    auto admin = session.add(std::make_unique<VenueAdministrator>("Venue Admin", "admin@mets.com"));
    admin.modify()->setPassword("admin1234");

    auto manager = session.add(std::make_unique<Manager>("Morgan Manager", "manager@mets.com"));
    manager.modify()->setPassword("manager1234");

    auto customer = session.add(std::make_unique<Customer>("Casey Customer", "customer@mets.com",
                                                           Wt::WDate(2003, 5, 14)));
    customer.modify()->setPassword("customer1234");

    // one event with a price for every section
    dbo::ptr<Event> jazz = session.add(std::make_unique<Event>(
        "Summer Jazz Night", "The Shoals Jazz Quartet",
        Wt::WDate(2026, 12, 12), Wt::WTime(19, 0), Wt::WTime(22, 0)));
    jazz.modify()->setDescription(
        "An evening of smooth jazz with the Shoals Jazz Quartet, playing classics and a few of their "
        "own songs. Doors open at 6:00 PM. Student and senior discounts are available, and groups get "
        "a discount too.");
    venue.modify()->hostEvent(jazz);

    // placeholder prices, the managers will set the real ones later
    const std::map<std::string, double> prices = {
        {"VIP", 399.99}, {"A", 149.99}, {"B", 179.99}, {"C", 149.99},
        {"D", 89.99}, {"E", 109.99}, {"F", 89.99}, {"G", 59.99}};
    for (dbo::ptr<EventSection> es : jazz->getEventSections())
        es.modify()->setPrice(prices.at(es->getSection()->getName()));

    // pretend some tickets were already sold so the seat map shows some gray dots
    const std::map<std::string, int> alreadySold = {{"B", 20}, {"E", 15}, {"G", 40}};
    for (dbo::ptr<EventSection> es : jazz->getEventSections()) {
        auto sold = alreadySold.find(es->getSection()->getName());
        if (sold != alreadySold.end())
            es.modify()->reserve(sold->second);
    }
}
