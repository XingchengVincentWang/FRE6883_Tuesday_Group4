#include "Stock.h"

#include "EarningsData.h"

#include <cmath>
#include <stdexcept>

namespace fre {

Stock::Stock(const EarningsRecord& earnings)
    : ticker_(earnings.ticker),
      sector_("Unknown"),
      announcementDate_(earnings.announcementDate),
      periodEnding_(earnings.periodEnding),
      estimatedEPS_(earnings.estimatedEPS),
      reportedEPS_(earnings.reportedEPS),
      surprise_(earnings.surprise),
      surprisePercentage_(earnings.surprisePercentage),
      reportTime_(earnings.reportTime)
{
    if (ticker_.empty()) {
        throw std::invalid_argument("Stock ticker cannot be empty");
    }
}

const std::string& Stock::getTicker() const { return ticker_; }
const std::string& Stock::getSector() const { return sector_; }
const std::string& Stock::getGroup() const { return group_; }
const std::string& Stock::getAnnouncementDate() const { return announcementDate_; }
const std::string& Stock::getPeriodEnding() const { return periodEnding_; }
double Stock::getEstimatedEPS() const { return estimatedEPS_; }
double Stock::getReportedEPS() const { return reportedEPS_; }
double Stock::getSurprise() const { return surprise_; }
double Stock::getSurprisePercentage() const { return surprisePercentage_; }
const std::string& Stock::getReportTime() const { return reportTime_; }
const std::string& Stock::getDay0() const { return day0_; }
const std::map<std::string, double>& Stock::getPriceHistory() const
{
    return adjustedCloses_;
}
double Stock::getAdjustedClose(const std::string& date) const
{
    return adjustedCloses_.at(date);
}

void Stock::setSector(const std::string& sector)
{
    sector_ = sector.empty() ? "Unknown" : sector;
}
void Stock::setGroup(const std::string& group)
{
    if (group != "Beat" && group != "Meet" && group != "Miss") {
        throw std::invalid_argument("Unknown stock group: " + group);
    }
    group_ = group;
}
void Stock::setDay0(const std::string& date) { day0_ = date; }
void Stock::setAdjustedClose(const std::string& date, double price)
{
    if (date.empty() || !std::isfinite(price) || price <= 0.0) {
        throw std::invalid_argument("Invalid adjusted close price");
    }
    adjustedCloses_[date] = price;
}

} // namespace fre
