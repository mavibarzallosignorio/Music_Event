#pragma once
// DiscountsPage: the manager chooses and saves discounts for an event.
// Owner: Teammate 3 (Discounts & pricing)

#include <Wt/WContainerWidget.h>
#include "Pricing.h"
#include <vector>

namespace Wt {
    class WComboBox;
    class WDoubleSpinBox;
    class WSpinBox;
    class WText;
}

class DiscountsPage : public Wt::WContainerWidget {
public:
    DiscountsPage();

private:
    void loadEvent();
    void saveDiscounts();
    void calculateQuote();
    long long getSelectedEventId() const;
    Pricing::DiscountRules getFormRules() const;

    Wt::WComboBox* events_ = nullptr;
    std::vector<long long> eventIds_;
    Wt::WDoubleSpinBox* studentRate_ = nullptr;
    Wt::WDoubleSpinBox* seniorRate_ = nullptr;
    Wt::WDoubleSpinBox* groupRate_ = nullptr;
    Wt::WSpinBox* minimumAge_ = nullptr;
    Wt::WSpinBox* minimumTickets_ = nullptr;
    Wt::WDoubleSpinBox* price_ = nullptr;
    Wt::WSpinBox* quantity_ = nullptr;
    Wt::WSpinBox* students_ = nullptr;
    Wt::WSpinBox* seniors_ = nullptr;
    Wt::WSpinBox* reportedAge_ = nullptr;
    Wt::WText* error_ = nullptr;
    Wt::WText* success_ = nullptr;
    Wt::WText* result_ = nullptr;
};

