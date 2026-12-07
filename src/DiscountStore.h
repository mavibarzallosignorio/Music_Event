#ifndef DISCOUNTSTORE_H
#define DISCOUNTSTORE_H

#include <Wt/Dbo/Dbo.h>

#include "EventDiscounts.h"
#include "Pricing.h"

namespace DiscountStore {
    /** Adds the discount table if an existing database doesn't have it yet. */
    void ensureSchema(dbo::SqlConnectionPool& pool);

    /**
     * Reads the rules for an event. If none were saved, all discounts are off.
     * Call this while a dbo::Transaction is open.
     */
    Pricing::DiscountRules load(dbo::Session& session, long long eventId);

    /** Checks and saves an upcoming event's rules inside an open transaction. */
    void save(dbo::Session& session, long long eventId,
              const Pricing::DiscountRules& rules);
}

#endif // DISCOUNTSTORE_H
