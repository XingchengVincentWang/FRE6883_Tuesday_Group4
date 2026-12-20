#pragma once
#include <string>
#include <vector>
#include <map>
#include "StockGrouping.h"              // Part 1: Stock, EarningsRecord, GroupingResult
#include "TradingCalendar.h"
#include "AnnouncementTimingModel.h"

namespace fre {

    const double CONFIDENCE_THRESHOLD = 0.65;
    using TimingPredictions = std::map<std::string, TimingPrediction>;

    // Ask the announcement timing model to predict.
    bool predictTiming(AnnouncementTimingModel* model, const std::string& ticker,
                    std::string& timing, double& confidence);

    //Compute Day 0
    std::string computeDay0(const Stock& stock, const TradingCalendar& cal, AnnouncementTimingModel* model,
                            bool& usedModel, TimingPredictions* predictions = nullptr);

    // loop through each group, compute day 0 for each stock
    void assignDay0ForGroup(std::map<std::string, Stock>& group, const TradingCalendar& cal,
                            AnnouncementTimingModel* model, int& known, int& fromModel, int& fallback,
                            TimingPredictions* predictions = nullptr);
    //known = given announcement time
    //fromModel = decided by the model
    //fallback = unknown + model failed

    void assignDay0(GroupingResult& grouped, const TradingCalendar& cal, AnnouncementTimingModel* model,
                    TimingPredictions* predictions = nullptr);
    void validateTimingModel(const std::vector<EarningsRecord>& earnings, AnnouncementTimingModel* model);

}
