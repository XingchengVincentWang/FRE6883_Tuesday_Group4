#include "GnuPlot.h"
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace fre {
using namespace std;

Gnuplot::Gnuplot(const string& title_, const string& xlabel_, const string& ylabel_,
                 const vector<double>& xData_, const vector<vector<double>>& yData_)
    : title(title_), xlabel(xlabel_), ylabel(ylabel_), xData(xData_), yData(yData_),
      gnuplotPipe(nullptr)
{
}

Gnuplot::~Gnuplot()
{
    closePipe();
}

bool Gnuplot::closePipe()
{
    if (!gnuplotPipe) return true;
    const int status = pclose(gnuplotPipe);
    gnuplotPipe = nullptr;
    return status == 0;
}

bool Gnuplot::plot()
{
    if (xData.empty() || yData.empty() || yData.size() > 3) return false;
    for (double day : xData)
        if (!isfinite(day)) return false;
    for (const vector<double>& series : yData) {
        if (series.size() != xData.size()) return false;
        for (double value : series)
            if (!isfinite(value)) return false;
    }

    const char* display = getenv("DISPLAY");
    if (!display || !*display)
        throw runtime_error("No X11 display. Enable X11 forwarding before plotting.");

    const char* groups[] = {"Beat", "Meet", "Miss"};
    const char* colors[] = {"#9400d3", "#009e73", "#56b4e9"};
    ostringstream plotCommand;
    plotCommand << "plot ";
    for (size_t i = 0; i < yData.size(); ++i) {
        if (i > 0) plotCommand << ", ";
        plotCommand << "'-' using 1:2 with lines lw 2 lc rgb '" << colors[i]
                    << "' title '" << groups[i] << "'";
    }

    // Start gnuplot only after validation, so a failed plot can be retried from the menu.
    gnuplotPipe = popen("gnuplot -persist", "w");
    if (!gnuplotPipe) return false;
    const string command = plotCommand.str();
    // A closed X11 connection must not terminate the study or discard downloaded prices.
    const auto previous = signal(SIGPIPE, SIG_IGN);
    fprintf(gnuplotPipe, "set terminal x11 enhanced size 1000,620 title '%s'\n", title.c_str());
    fprintf(gnuplotPipe, "set grid\nset key top center horizontal\n");
    fprintf(gnuplotPipe, "set title '%s'\n", title.c_str());
    fprintf(gnuplotPipe, "set xlabel '%s'\nset ylabel '%s'\n", xlabel.c_str(), ylabel.c_str());
    fprintf(gnuplotPipe, "set xrange [%.17g:%.17g]\n", xData.front(), xData.back());
    fprintf(gnuplotPipe, "set arrow from 0, graph 0 to 0, graph 1 nohead lc rgb 'red'\n");
    fprintf(gnuplotPipe, "%s\n", command.c_str());

    // Each '-' above reads one series directly from the pipe, ending at 'e'.
    for (const vector<double>& series : yData) {
        for (size_t i = 0; i < xData.size(); ++i)
            fprintf(gnuplotPipe, "%.17g %.17g\n", xData[i], series[i]);
        fprintf(gnuplotPipe, "e\n");
    }
    fprintf(gnuplotPipe, "exit\n");
    const bool sent = fflush(gnuplotPipe) == 0 && !ferror(gnuplotPipe);
    const bool success = closePipe();
    if (previous != SIG_ERR) signal(SIGPIPE, previous);
    return sent && success;
}

} // namespace fre
