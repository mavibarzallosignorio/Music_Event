#include "DiscountStore.h"

#include <stdexcept>

#include "Database.h"
#include "Event.h"
#include "EventSection.h"
#include "Section.h"
#include "Venue.h"

void DiscountStore::ensureSchema(dbo::SqlConnectionPool& pool)
{
    dbo::Session session;
    session.setConnectionPool(pool);
    Database::mapClasses(session);
    dbo::Transaction transaction(session);
    session.execute(
        "CREATE TABLE IF NOT EXISTS event_discount ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, version INTEGER NOT NULL, "
        "event_id BIGINT NOT NULL REFERENCES event(id) ON DELETE CASCADE, "
        "student_rate INTEGER NOT NULL, senior_rate INTEGER NOT NULL, "
        "minimum_age INTEGER NOT NULL, group_rate INTEGER NOT NULL, "
        "minimum_tickets INTEGER NOT NULL)");
    session.execute("CREATE UNIQUE INDEX IF NOT EXISTS event_discount_event ON event_discount(event_id)");
    transaction.commit();
}

Pricing::DiscountRules DiscountStore::load(dbo::Session& session, long long eventId)
{
    dbo::ptr<EventDiscounts> discounts = session.find<EventDiscounts>()
        .where("event_id = ?").bind(eventId).resultValue();
    if (discounts) {
        return discounts->getRules();
    }
    return Pricing::DiscountRules();
}

void DiscountStore::save(dbo::Session& session, long long eventId,
                         const Pricing::DiscountRules& rules)
{
    rules.validate();
    dbo::ptr<Event> event = session.find<Event>().where("id = ?").bind(eventId).resultValue();
    if (!event || !event->isUpcoming())
        throw std::invalid_argument("Choose a scheduled event that has not passed.");

    dbo::ptr<EventDiscounts> discounts = session.find<EventDiscounts>()
        .where("event_id = ?").bind(eventId).resultValue();
    if (discounts) {
        discounts.modify()->setRules(rules);
    } else {
        session.add(std::make_unique<EventDiscounts>(eventId, rules));
    }
}

