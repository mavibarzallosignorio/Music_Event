#pragma once
// SeatMap: the picture of the venue on the event page. The stage is at the top and every
// section is drawn as curved rows of dots, one dot per seat, with the section's name on it.
// Owner: Maria (Venue & tickets page)

#include <string>
#include <vector>

#include <Wt/WColor.h>
#include <Wt/WPaintedWidget.h>
#include <Wt/WPointF.h>

/**
 * What the seat map needs to know about each section. The page copies the numbers in here,
 * that way the drawing code doesn't need the database at all.
 */
struct SeatMapSection {
    std::string name;
    int capacity = 0;   // total seats in the section
    int sold = 0;       // seats that are already taken
    int chosen = 0;     // seats the customer is picking right now
    Wt::WColor color;
};

/**
 * This draws the venue kind of like a real concert hall seating chart. The sections get
 * grouped into tiers going back from the stage:
 *   - the first section (VIP) gets the front row all to itself
 *   - then the next sections go three at a time, left / middle / right (A B C, then D E F)
 *   - if there's one section left over at the end it gets the whole back row (like G)
 * So it works no matter how many sections the venue administrator makes.
 *
 * Every dot is a seat. The section's color means the seat is still available, light gray means
 * it's sold, and dark gray means it's one of the seats the customer is picking right now. Our
 * seats are general admission inside each section (SRS 2.5), so the dots don't stand for
 * specific seat numbers, they're just there so people can see how big and how full each
 * section is. If the venue is really big then one dot counts as more than one seat, so the
 * picture doesn't get huge.
 *
 * It's a WPaintedWidget, which is Wt's widget for drawing your own stuff. Wt calls paintEvent
 * whenever it needs to draw it, and we call update() when something changes.
 *
 * @author (your name here)
 */
class SeatMap : public Wt::WPaintedWidget {
public:
    /**
     * Makes the seat map and figures out where every dot goes.
     * @param sections the sections in order, the first one is the closest to the stage
     */
    explicit SeatMap(std::vector<SeatMapSection> sections);

    /**
     * Changes how many seats the customer picked in one section and redraws the map, so they
     * can see their seats light up.
     * @param index which section (same order as the list given to the constructor)
     * @param chosen how many tickets they want in that section
     */
    void setChosen(std::size_t index, int chosen);

    /** @return how many seats one dot stands for (usually just 1) */
    int getSeatsPerDot() const { return seatsPerDot_; }

    /**
     * The color for a section, based on its position. The legend and the ticket list use this
     * too so everything matches the dots.
     */
    static Wt::WColor colorFor(std::size_t index);

protected:
    void paintEvent(Wt::WPaintDevice* paintDevice) override;

private:
    /** Where the dots of one section go, plus where its name label goes. */
    struct SectionLayout {
        std::vector<Wt::WPointF> dots;
        Wt::WPointF labelCenter;
    };

    /** Splits the sections into tiers and works out where every dot goes. */
    void layoutSeats();

    /** Draws a section's name in a little white pill on top of its dots. */
    void drawLabel(Wt::WPainter& painter, const std::string& text, const Wt::WPointF& center,
                   const Wt::WColor& color) const;

    /** @return how many dots we need for a number of seats */
    int dotsFor(int seats) const;

    std::vector<SeatMapSection> sections_;
    std::vector<SectionLayout> layout_;
    int seatsPerDot_ = 1;
    double width_ = 0;
    double height_ = 0;
    double centerX_ = 0;   // the rows curve around this point, which is the middle of the stage
    double centerY_ = 0;
};
