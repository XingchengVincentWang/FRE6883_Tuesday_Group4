// Professor's Code
#pragma once

#include <onnxruntime_cxx_api.h>
#include <string>

using namespace std;

struct TimingPrediction
{
    string predictedReportTime;
    double confidenceProbability;
};

class AnnouncementTimingModel
{
public:
    AnnouncementTimingModel(const string& modelPath);
    TimingPrediction predict(const string& ticker);
private:
    Ort::Env env;
    Ort::SessionOptions sessionOptions;
    Ort::Session session;
};
