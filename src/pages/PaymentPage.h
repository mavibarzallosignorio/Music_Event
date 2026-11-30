#pragma once
// PaymentPage: shows the tickets the customer picked (from MetsApp::cart()) with the total.
// Right now it's just the order summary, the discounts and the actual purchase get added here
// once we have the Discount, Purchase and Ticket classes.
// Owner: Teammate 4 (Purchasing & reports), order summary started by Maria

#include <Wt/WContainerWidget.h>

class PaymentPage : public Wt::WContainerWidget {
public:
    PaymentPage();
};
