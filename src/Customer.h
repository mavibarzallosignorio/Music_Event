#ifndef CUSTOMER_H
#define CUSTOMER_H

#include <map>
#include <string>
#include <vector>

#include <Wt/Dbo/Dbo.h>
#include <Wt/Dbo/WtSqlTraits.h>
#include <Wt/WDate.h>

#include "User.h"

namespace dbo = Wt::Dbo;

/**
 * A customer is someone from the public who buys tickets. On top of what every User has, we
 * save their date of birth so the senior (age) discount can be checked.
 *
 * The customer owns their purchase history and creates a Purchase when tickets are confirmed.
 *
 * @author (your name here)
 */
class Customer : public User, public dbo::Dbo<Customer> {
public:
    /** Default constructor, Wt::Dbo needs it to load customers from the database. */
    Customer();

    /**
     * Makes a new customer. Call setPassword() on it before saving.
     * @param name full name
     * @param email email address (saved in lowercase)
     * @param dateOfBirth used for age discounts
     */
    Customer(const std::string& name, const std::string& email, const Wt::WDate& dateOfBirth);

    const Wt::WDate& getDateOfBirth() const;

    /** @return the customer's age in whole years today (UML: getAge) */
    int getAge() const;

    /** Records a purchase for this customer. Call while a dbo::Transaction is open. */
    dbo::ptr<class Purchase> purchaseTickets(dbo::ptr<class Event> event,
                                             const std::map<long long, int>& quantities,
                                             std::string& error);

    /** Returns this customer's purchases, newest first. Call while a dbo::Transaction is open. */
    std::vector<dbo::ptr<class Purchase>> viewPurchases() const;

    std::string getRole() const override;
    std::string getUserId() const override;

    template <class Action>
    void persist(Action& a) {
        persistUser(a);
        dbo::field(a, dateOfBirth, "date_of_birth");
        dbo::hasMany(a, purchases, dbo::ManyToOne, "customer");
    }

private:
    Wt::WDate dateOfBirth;
    dbo::collection<dbo::ptr<class Purchase>> purchases;
};

DBO_EXTERN_TEMPLATES(Customer)

#endif // CUSTOMER_H
