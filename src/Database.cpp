#include "Database.h"

#include <Wt/Dbo/FixedSqlConnectionPool.h>
#include <Wt/Dbo/backend/Sqlite3.h>

#include "Customer.h"
#include "Event.h"
#include "EventSection.h"
#include "Manager.h"
#include "Purchase.h"
#include "Section.h"
#include "Ticket.h"
#include "Venue.h"
#include "VenueAdministrator.h"

namespace Database {

std::unique_ptr<dbo::SqlConnectionPool> createConnectionPool(const std::string& file)
{
    auto connection = std::make_unique<dbo::backend::Sqlite3>(file);
    connection->setProperty("show-queries", "false");
    // up to 5 browser tabs can use the database at the same moment
    return std::make_unique<dbo::FixedSqlConnectionPool>(std::move(connection), 5);
}

void mapClasses(dbo::Session& session)
{
    // same table names as venue_test.cpp
    session.mapClass<Venue>("venue");
    session.mapClass<Section>("section");
    session.mapClass<Event>("event");
    session.mapClass<EventSection>("event_section");

    session.mapClass<Customer>("customer");
    session.mapClass<Manager>("manager");
    session.mapClass<VenueAdministrator>("venue_administrator");
    session.mapClass<Purchase>("purchase");
    session.mapClass<Ticket>("ticket");

    // Teammates: add your classes here, e.g.
    // session.mapClass<Discount>("discount");
}

void createWithSampleData(dbo::SqlConnectionPool& pool)
{
    dbo::Session session;
    session.setConnectionPool(pool);
    mapClasses(session);

    session.createTables();

    dbo::Transaction transaction(session);
    addSampleData(session);
}

void ensurePurchaseTables(dbo::SqlConnectionPool& pool)
{
    dbo::Session session;
    session.setConnectionPool(pool);
    mapClasses(session);

    dbo::Transaction transaction(session);
    session.execute(
        "CREATE TABLE IF NOT EXISTS \"purchase\" ("
        "\"id\" integer primary key autoincrement, "
        "\"version\" integer not null, "
        "\"event_title\" text not null, "
        "\"event_date\" text, "
        "\"purchased_at\" text, "
        "\"total\" double precision not null, "
        "\"customer_id\" bigint, "
        "\"event_id\" bigint, "
        "constraint \"fk_purchase_customer\" foreign key (\"customer_id\") "
        "references \"customer\" (\"id\") deferrable initially deferred, "
        "constraint \"fk_purchase_event\" foreign key (\"event_id\") "
        "references \"event\" (\"id\") deferrable initially deferred)"
    ).run();
    session.execute(
        "CREATE TABLE IF NOT EXISTS \"ticket\" ("
        "\"id\" integer primary key autoincrement, "
        "\"version\" integer not null, "
        "\"event_section_id\" bigint not null, "
        "\"section_name\" text not null, "
        "\"price_paid\" double precision not null, "
        "\"purchase_id\" bigint, "
        "constraint \"fk_ticket_purchase\" foreign key (\"purchase_id\") "
        "references \"purchase\" (\"id\") deferrable initially deferred)"
    ).run();
    transaction.commit();
}

dbo::ptr<Venue> getVenue(dbo::Session& session)
{
    return session.find<Venue>().orderBy("id").limit(1).resultValue();
}

Account findAccount(dbo::Session& session, const std::string& email)
{
    const std::string normalized = User::normalizeEmail(email);
    Account account;
    account.customer = session.find<Customer>().where("email = ?").bind(normalized).resultValue();
    if (!account.customer)
        account.manager = session.find<Manager>().where("email = ?").bind(normalized).resultValue();
    if (!account.customer && !account.manager)
        account.admin = session.find<VenueAdministrator>().where("email = ?").bind(normalized).resultValue();
    return account;
}

bool emailInUse(dbo::Session& session, const std::string& email)
{
    return findAccount(session, email).user() != nullptr;
}

const User* Account::user() const
{
    if (customer) return customer.get();
    if (manager) return manager.get();
    if (admin) return admin.get();
    return nullptr;
}

} // namespace Database
