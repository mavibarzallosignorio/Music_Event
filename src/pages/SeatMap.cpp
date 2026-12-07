#include "pages/SeatMap.h"

#include <algorithm>
#include <cmath>

#include <Wt/WBrush.h>
#include <Wt/WFont.h>
#include <Wt/WPainter.h>
#include <Wt/WPainterPath.h>
#include <Wt/WPen.h>
#include <Wt/WRectF.h>

namespace {
    // these numbers control how the map looks, feel free to play with them
    const double PI = 3.14159265358979323846;
    const double SPAN_DEGREES = 130.0;     // how wide the curve of the rows is
    const double DOT_SPACING = 12.0;       // space between dots and between rows
    const double DOT_RADIUS = 4.2;         // how big each dot is
    const double FIRST_ROW_RADIUS = 95.0;  // how far the first row is from the middle of the stage
    const double TIER_GAP = 22.0;          // walkway between the front and back tiers
    const double AISLE = 26.0;             // walkway between two sections next to each other
    const int MAX_DOTS = 1600;             // past this, one dot stands for more than 1 seat

    const double STAGE_TOP = 10.0;
    const double STAGE_WIDTH = 260.0;
    const double STAGE_HEIGHT = 50.0;

    const Wt::WColor SOLD_COLOR(205, 205, 205);
    const Wt::WColor CHOSEN_COLOR(45, 45, 45);
}

SeatMap::SeatMap(std::vector<SeatMapSection> sections)
    : sections_(std::move(sections))
{
    int totalSeats = 0;
    for (const SeatMapSection& section : sections_)
        totalSeats += section.capacity;
    // this rounds up, so 2000 seats would be 2 seats per dot
    seatsPerDot_ = std::max(1, (totalSeats + MAX_DOTS - 1) / MAX_DOTS);

    layoutSeats();
    resize(width_, height_);
}

Wt::WColor SeatMap::colorFor(std::size_t index)
{
    // gold, teal, blue, green, lavender, coral, pink, purple (same as our venue drawing)
    static const Wt::WColor colors[] = {
        Wt::WColor(245, 185, 30),  Wt::WColor(38, 150, 150),  Wt::WColor(66, 165, 245),
        Wt::WColor(100, 185, 100), Wt::WColor(190, 130, 220), Wt::WColor(245, 100, 100),
        Wt::WColor(240, 120, 180), Wt::WColor(120, 60, 160)
    };
    return colors[index % 8];
}

int SeatMap::dotsFor(int seats) const
{
    if (seats <= 0)
        return 0;
    return (seats + seatsPerDot_ - 1) / seatsPerDot_;
}

void SeatMap::layoutSeats()
{
    layout_.assign(sections_.size(), SectionLayout());

    // ---- step 1: split the sections into tiers ----
    // first section alone, then groups of 3, and a single leftover gets the whole back row
    std::vector<std::vector<std::size_t>> tiers;
    if (!sections_.empty())
        tiers.push_back({0});
    for (std::size_t i = 1; i < sections_.size(); i += 3) {
        std::vector<std::size_t> tier;
        for (std::size_t j = i; j < std::min(i + 3, sections_.size()); j++)
            tier.push_back(j);
        tiers.push_back(tier);
    }

    // ---- step 2: put the dots in, one tier at a time going back from the stage ----
    const double span = SPAN_DEGREES * PI / 180.0;
    const double firstAngle = PI / 2.0 - span / 2.0;   // PI/2 is straight down from the stage
    double tierRadius = FIRST_ROW_RADIUS;
    double outerRadius = tierRadius;

    for (const std::vector<std::size_t>& tier : tiers) {
        // every section in the tier gets the same slice of the curve, minus an aisle between them
        double slice = span / tier.size();
        double aisleAngle = AISLE / tierRadius;
        int deepestRows = 0;

        for (std::size_t k = 0; k < tier.size(); k++) {
            std::size_t index = tier[k];
            // the angles go from right to left on the screen, so we flip the order to get
            // the first section of the tier on the left (A B C reads left to right)
            std::size_t slot = tier.size() - 1 - k;
            double start = firstAngle + slot * slice + (slot > 0 ? aisleAngle / 2.0 : 0.0);
            double end = firstAngle + (slot + 1) * slice - (slot + 1 < tier.size() ? aisleAngle / 2.0 : 0.0);
            double width = end - start;

            int remaining = dotsFor(sections_[index].capacity);
            int rows = 0;
            double radius = tierRadius;
            while (remaining > 0) {
                // rows further from the stage are longer, so they fit more dots
                int fit = std::max(1, static_cast<int>(std::floor(radius * width / DOT_SPACING)));
                int inRow = std::min(fit, remaining);
                // if the last row isn't full we center it so it doesn't look lopsided
                double offset = (fit - inRow) / 2.0;
                for (int j = 0; j < inRow; j++) {
                    double angle = start + (j + offset + 0.5) * width / fit;
                    layout_[index].dots.push_back(Wt::WPointF(radius * std::cos(angle),
                                                              radius * std::sin(angle)));
                }
                remaining -= inRow;
                radius += DOT_SPACING;
                rows++;
            }

            // the name goes in the middle of the section
            double middleAngle = (start + end) / 2.0;
            double middleRadius = tierRadius + std::max(0, rows - 1) * DOT_SPACING / 2.0;
            layout_[index].labelCenter = Wt::WPointF(middleRadius * std::cos(middleAngle),
                                                     middleRadius * std::sin(middleAngle));
            deepestRows = std::max(deepestRows, rows);
        }

        outerRadius = tierRadius + std::max(0, deepestRows - 1) * DOT_SPACING;
        tierRadius = outerRadius + DOT_SPACING + TIER_GAP;   // the next tier starts after a walkway
    }

    // ---- step 3: now we know how big the picture has to be ----
    width_ = std::max(STAGE_WIDTH + 80.0, 2.0 * outerRadius * std::sin(span / 2.0) + 60.0);
    centerX_ = width_ / 2.0;
    centerY_ = STAGE_TOP + STAGE_HEIGHT / 2.0;
    height_ = centerY_ + outerRadius + DOT_RADIUS + 12.0;
}

void SeatMap::setChosen(std::size_t index, int chosen)
{
    if (index >= sections_.size())
        return;
    sections_[index].chosen = std::max(0, chosen);
    update();   // tells Wt to call paintEvent again
}

void SeatMap::drawLabel(Wt::WPainter& painter, const std::string& text, const Wt::WPointF& center,
                        const Wt::WColor& color) const
{
    const double h = 30.0;
    const double w = std::max(h + 10.0, 22.0 + 13.0 * text.size());
    const double r = h / 2.0;
    const double x = center.x() - w / 2.0;
    const double y = center.y() - h / 2.0;

    // a white pill with a colored border (two half circles joined by straight lines)
    Wt::WPainterPath pill;
    pill.arcMoveTo(x + r, y + r, r, 90);
    pill.arcTo(x + r, y + r, r, 90, 180);
    pill.arcTo(x + w - r, y + r, r, 270, 180);
    pill.closeSubPath();

    Wt::WPen border(color);
    border.setWidth(2.5);
    painter.setPen(border);
    painter.setBrush(Wt::WBrush(Wt::WColor(255, 255, 255)));
    painter.drawPath(pill);

    // the name itself, in a darker version of the section color so it's easy to read
    Wt::WColor dark(color.red() * 6 / 10, color.green() * 6 / 10, color.blue() * 6 / 10);
    painter.setPen(Wt::WPen(dark));
    painter.drawText(Wt::WRectF(x, y, w, h), Wt::AlignmentFlag::Center | Wt::AlignmentFlag::Middle,
                     Wt::WString::fromUTF8(text));
}

void SeatMap::paintEvent(Wt::WPaintDevice* paintDevice)
{
    Wt::WPainter painter(paintDevice);
    painter.setRenderHint(Wt::RenderHint::Antialiasing);

    Wt::WFont bold;
    bold.setFamily(Wt::FontFamily::SansSerif);
    bold.setWeight(Wt::FontWeight::Bold);

    // ---- the stage ----
    Wt::WRectF stage(centerX_ - STAGE_WIDTH / 2.0, STAGE_TOP, STAGE_WIDTH, STAGE_HEIGHT);
    Wt::WPen stageBorder(Wt::WColor(60, 60, 60));
    stageBorder.setWidth(1.5);
    painter.setPen(stageBorder);
    painter.setBrush(Wt::WBrush(Wt::WColor(215, 216, 220)));
    painter.drawRect(stage);
    bold.setSize(Wt::WLength(24));
    painter.setFont(bold);
    painter.setPen(Wt::WPen(Wt::WColor(40, 40, 40)));
    painter.drawText(stage, Wt::AlignmentFlag::Center | Wt::AlignmentFlag::Middle, "STAGE");

    // ---- the seats (no outline around the dots, so no pen) ----
    painter.setPen(Wt::WPen(Wt::PenStyle::None));
    for (std::size_t i = 0; i < sections_.size(); i++) {
        const SeatMapSection& section = sections_[i];
        const int soldDots = dotsFor(section.sold);
        const int chosenDots = dotsFor(section.chosen);
        const std::vector<Wt::WPointF>& dots = layout_[i].dots;

        for (std::size_t j = 0; j < dots.size(); j++) {
            // front rows fill up first: sold seats, then the customer's seats, then what's left
            const int dot = static_cast<int>(j);
            if (dot < soldDots)
                painter.setBrush(Wt::WBrush(SOLD_COLOR));
            else if (dot < soldDots + chosenDots)
                painter.setBrush(Wt::WBrush(CHOSEN_COLOR));
            else
                painter.setBrush(Wt::WBrush(section.color));

            painter.drawEllipse(centerX_ + dots[j].x() - DOT_RADIUS, centerY_ + dots[j].y() - DOT_RADIUS,
                                DOT_RADIUS * 2, DOT_RADIUS * 2);
        }
    }

    // ---- the section names go on top of the dots ----
    bold.setSize(Wt::WLength(17));
    painter.setFont(bold);
    for (std::size_t i = 0; i < sections_.size(); i++) {
        if (layout_[i].dots.empty())
            continue;
        Wt::WPointF center(centerX_ + layout_[i].labelCenter.x(), centerY_ + layout_[i].labelCenter.y());
        drawLabel(painter, sections_[i].name, center, sections_[i].color);
    }
}
