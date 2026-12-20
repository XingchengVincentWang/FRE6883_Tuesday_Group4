#pragma once

#include <map>
#include <string>

namespace fre {

struct EarningsRecord;

// One stock and the earnings event used by the study.
class Stock {
private:
    std::string ticker_;
    std::string sector_;
    std::string group_;
    std::string announcementDate_;
    std::string periodEnding_;
    double estimatedEPS_;
    double reportedEPS_;
    double surprise_;
    double surprisePercentage_;
    std::string reportTime_;
    std::string day0_;
    std::map<std::string, double> adjustedCloses_;

public:
    explicit Stock(const EarningsRecord& earnings);

    const std::string& getTicker() const;
    const std::string& getSector() const;
    const std::string& getGroup() const;
    const std::string& getAnnouncementDate() const;
    const std::string& getPeriodEnding() const;
    double getEstimatedEPS() const;
    double getReportedEPS() const;
    double getSurprise() const;
    double getSurprisePercentage() const;
    const std::string& getReportTime() const;
    const std::string& getDay0() const;
    const std::map<std::string, double>& getPriceHistory() const;
    double getAdjustedClose(const std::string& date) const;

    void setSector(const std::string& sector);
    void setGroup(const std::string& group);
    void setDay0(const std::string& date);
    void setAdjustedClose(const std::string& date, double price);
};

} // namespace fre
