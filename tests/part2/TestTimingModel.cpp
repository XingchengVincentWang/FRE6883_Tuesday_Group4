// Professor's Code
#include <limits.h>
#include <unistd.h>
#include <stdexcept>
#include <iomanip>
#include <iostream>

#include "AnnouncementTimingModel.h"

using namespace std;

int main()
{
    string ticker;
    cout << "Please enter a stock ticker: ";
    cin >> ticker;

    try
    {
        char executablePath[PATH_MAX];
        const ssize_t length = readlink("/proc/self/exe", executablePath, sizeof(executablePath) - 1);
        if (length < 0 || length >= static_cast<ssize_t>(sizeof(executablePath) - 1))
            throw runtime_error("Cannot determine the executable folder.");
        executablePath[length] = '\0';
        const string executable(executablePath);
        const string modelPath = executable.substr(0, executable.find_last_of('/'))
                               + "/model/announcement_timing_model.onnx";
        AnnouncementTimingModel model(modelPath);
        const TimingPrediction prediction = model.predict(ticker);
        cout << endl << "Report time: " << prediction.predictedReportTime << endl << endl
                  << "Confidence: " << fixed << setprecision(2)
                  << 100.0 * prediction.confidenceProbability << "%" << endl;
    }
    catch (const exception& error)
    {
        cerr << "Model test failed: " << error.what() << endl;
        return 1;
    }

    return 0;
}
