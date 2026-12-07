#ifndef LINEITEM_H
#define LINEITEM_H

namespace Pricing {

/**
 * The pricing interface. A regular ticket and a discounted ticket both answer
 * getPrice(), so the order doesn't have to handle them differently.
 */
class LineItem {
public:
    virtual ~LineItem() = default;

    /** @return the price of this item in cents */
    virtual long long getPrice() const = 0;
};

} // namespace Pricing

#endif // LINEITEM_H
