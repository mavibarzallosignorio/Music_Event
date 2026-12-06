#ifndef SALESREPORT_H
#define SALESREPORT_H

#include <string>
#include <vector>

#include <Wt/Dbo/Dbo.h>

namespace dbo = Wt::Dbo;

class Event;

struct SectionSalesReport {
    std::string sectionName;
    int capacity = 0;
    int ticketsSold = 0;
    int ticketsAvailable = 0;
    double recordedSales = 0.0;
};

struct EventSalesReport {
    dbo::ptr<Event> event;
    int ticketsSold = 0;
    int ticketsAvailable = 0;
    double totalSales = 0.0;
    std::vector<SectionSalesReport> sections;
};

/** Builds manager-facing sales summaries from ticket inventory and recorded purchases. */
class SalesReport {
public:
    static std::vector<EventSalesReport> generate(dbo::Session& session);
};

#endif // SALESREPORT_H
