#include "SalesReport.h"

#include <map>
#include <utility>

#include "Event.h"
#include "EventSection.h"
#include "Purchase.h"
#include "Section.h"
#include "Ticket.h"

std::vector<EventSalesReport> SalesReport::generate(dbo::Session& session)
{
    std::map<long long, double> salesByEvent;
    for (const dbo::ptr<Purchase>& purchase : session.find<Purchase>().resultList()) {
        dbo::ptr<Event> event = purchase->getEvent();
        if (event)
            salesByEvent[event.id()] += purchase->getTotal();
    }

    std::map<std::pair<long long, long long>, double> salesBySection;
    for (const dbo::ptr<Ticket>& ticket : session.find<Ticket>().resultList()) {
        dbo::ptr<Purchase> purchase = ticket->getPurchase();
        if (!purchase || !purchase->getEvent())
            continue;
        salesBySection[{purchase->getEvent().id(), ticket->getEventSectionId()}] += ticket->getPricePaid();
    }

    std::vector<EventSalesReport> reports;
    const auto events = session.find<Event>().orderBy("event_date, start_time").resultList();
    for (const dbo::ptr<Event>& event : events) {
        EventSalesReport report;
        report.event = event;
        report.totalSales = salesByEvent[event.id()];

        for (const dbo::ptr<EventSection>& eventSection : event->getEventSections()) {
            SectionSalesReport section;
            section.sectionName = eventSection->getSection()->getName();
            section.capacity = eventSection->getSection()->getCapacity();
            section.ticketsSold = eventSection->getSold();
            section.ticketsAvailable = eventSection->getAvailable();
            section.recordedSales = salesBySection[{event.id(), eventSection.id()}];
            report.ticketsSold += section.ticketsSold;
            report.ticketsAvailable += section.ticketsAvailable;
            report.sections.push_back(section);
        }

        reports.push_back(std::move(report));
    }
    return reports;
}
