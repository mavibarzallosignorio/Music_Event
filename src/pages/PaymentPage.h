#pragma once
// PaymentPage: shows the tickets the customer picked (from MetsApp::cart()) with the total.
// Right now it's just the order summary, the discounts and the actual purchase get added here
// once we have the Discount, Purchase and Ticket classes.

#include <Wt/WContainerWidget.h>

namespace Wt {
class WText;
class WLineEdit;
class WPasswordEdit;
}

class PaymentPage : public Wt::WContainerWidget {
public:
    PaymentPage();

private:
    void confirmPurchase();

    Wt::WText* error_ = nullptr;
    Wt::WLineEdit* cardholder_ = nullptr;
    Wt::WLineEdit* cardNumber_ = nullptr;
    Wt::WLineEdit* cardExpiry_ = nullptr;
    Wt::WPasswordEdit* cardSecurityCode_ = nullptr;
};
