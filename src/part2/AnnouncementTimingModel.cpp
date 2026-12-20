// Professor's Code
#include "AnnouncementTimingModel.h"
#include <stdexcept>
#include <vector>

const Ort::SessionOptions& ConfigureSessionOptions(Ort::SessionOptions& options)
{
    options.SetIntraOpNumThreads(1);
    options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);
    return options;
}

AnnouncementTimingModel::AnnouncementTimingModel(const string& modelPath) :
    env(ORT_LOGGING_LEVEL_WARNING, "announcement-timing"), sessionOptions(),
    session(env, modelPath.c_str(), ConfigureSessionOptions(sessionOptions))
{
}

TimingPrediction AnnouncementTimingModel::predict(const string& ticker)
{
    Ort::AllocatorWithDefaultOptions allocator;
    const int64_t shape[] = {1, 1};
    Ort::Value input = Ort::Value::CreateTensor(
        allocator, shape, 2, ONNX_TENSOR_ELEMENT_DATA_TYPE_STRING);
    const char* inputStrings[] = {ticker.c_str()};
    input.FillStringTensor(inputStrings, 1);

    const char* inputNames[] = {"ticker"};
    const char* outputNames[] = {"label", "probabilities"};
    vector<Ort::Value> outputs = session.Run(
        Ort::RunOptions(NULL), inputNames, &input, 1, outputNames, 2);
    if (outputs.size() != 2 || !outputs[0].IsTensor() || !outputs[1].IsTensor())
        throw runtime_error("Unexpected ONNX timing-model output.");

    const int64_t label = outputs[0].GetTensorData<int64_t>()[0];
    if (label != 0 && label != 1)
        throw runtime_error("ONNX timing model returned an invalid class label.");
    const float* probabilities = outputs[1].GetTensorData<float>();
    const double probability = probabilities[label];

    const string predictedReportTime = label == 1 ? "AfterMarket" : "BeforeMarket";
    TimingPrediction prediction;
    prediction.predictedReportTime = predictedReportTime;
    prediction.confidenceProbability = probability;
    return prediction;
}
