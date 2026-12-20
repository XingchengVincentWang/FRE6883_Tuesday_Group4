#include "Day0.h"
#include <iostream>
#include <stdexcept>
using namespace std;

namespace fre {

    // Asks the TimingModel to predict Day 0 timing for the given stock
    bool predictTiming(AnnouncementTimingModel* model, const string& ticker,
                    string& timing, double& confidence)
    {
        if (model == NULL) return false;
        try {
            TimingPrediction p = model->predict(ticker);
            timing = p.predictedReportTime;         //  "BeforeMarket" or "AfterMarket"
            confidence = p.confidenceProbability;
            return true;
        } catch (const exception& e) {      // the model failed for this stock
            return false;
        }
    }

    // Compute Day 0 for one stock
    string computeDay0(const Stock& stock, const TradingCalendar& cal, AnnouncementTimingModel* model,
                    bool& usedModel, TimingPredictions* predictions)
    {
        usedModel = false;
        string timing = stock.getReportTime();   // "BeforeMarket", "AfterMarket", or "Unknown"
        string date = stock.getAnnouncementDate();  // (YYYY-MM-DD)

        // Unknown time: use the model only if it worked AND is at least 65% sure.
        if (timing == "Unknown") {
            double confidence = 0.0;
            const bool ok = predictTiming(model, stock.getTicker(), timing, confidence);
            // Keep the actual output for the stock detail screen, including low-confidence predictions.
            if (ok && predictions)
                (*predictions)[stock.getTicker()] = {timing, confidence};
            usedModel = ok && confidence >= CONFIDENCE_THRESHOLD;
            if (!usedModel) timing = "BeforeMarket";
        }

        // After market -> next trading day.
        // before/during market -> the announcement day.
        if (timing == "AfterMarket") return cal.nextAfter(date);
        return cal.onOrAfter(date);
    }

    void assignDay0ForGroup(map<string, Stock>& group, const TradingCalendar& cal,
                            AnnouncementTimingModel* model, int& known, int& fromModel, int& fallback,
                            TimingPredictions* predictions)
    {
        // itr->second = Stock
        for (map<string, Stock>::iterator itr = group.begin(); itr != group.end(); itr++)
        {
            bool usedModel;

            //call computeDay0 and store result in stock object
            itr->second.setDay0(computeDay0(itr->second, cal, model, usedModel, predictions));

            //Counter: known = given announcement time, fromModel = decided by the model, fallback = unknown + model failed
            if (itr->second.getReportTime() != "Unknown") known++;
            else if (usedModel) fromModel++;
            else fallback++;
        }
    }

    // Assign Day 0 for all groups: beat, meet, miss
    void assignDay0(GroupingResult& grouped, const TradingCalendar& cal, AnnouncementTimingModel* model,
                    TimingPredictions* predictions)
    {
        int known = 0, fromModel = 0, fallback = 0;
        if (predictions) predictions->clear();
        assignDay0ForGroup(grouped.beatStocks, cal, model, known, fromModel, fallback, predictions);
        assignDay0ForGroup(grouped.meetStocks, cal, model, known, fromModel, fallback, predictions);
        assignDay0ForGroup(grouped.missStocks, cal, model, known, fromModel, fallback, predictions);

        cout << "Day 0: " << known << " from the known report time, " << fromModel
            << " from the model (>= 65%), " << fallback << " announcement day (fallback)" << endl;
    }

    // Validate the performance of the announcement timing model using stocks of known report time
    void validateTimingModel(const vector<EarningsRecord>& earnings, AnnouncementTimingModel* model)
    {
        int tested = 0, correct = 0, confident = 0, confidentCorrect = 0;

        for (int i = 0; i < (int)earnings.size(); i++) {
            string actual = earnings[i].reportTime;
            string timing;
            double confidence;

            //skip if annoucemnt date unknown or model prediction failed
            if (actual == "Unknown" || !predictTiming(model, earnings[i].ticker, timing, confidence))
                continue;
            tested++;

            // check if the model's prediction matches the actual report time
            if (timing == actual) correct++;

            // check accuracy if confidence >=65%
            if (confidence >= CONFIDENCE_THRESHOLD) {
                confident++;
                if (timing == actual) confidentCorrect++;
            }
        }
        // Summary of the model's performance
        cout << "Timing model on " << tested << " known announcements: "
            << correct << " correct; with confidence >= 65%: "
            << confidentCorrect << " of " << confident << " correct" << endl;
    }

}
