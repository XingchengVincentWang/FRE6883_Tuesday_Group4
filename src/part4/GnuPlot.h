#ifndef GNUPLOT_H
#define GNUPLOT_H

#include <cstdio>
#include <string>
#include <vector>

namespace fre {

class Gnuplot {
private:
    std::string title;
    std::string xlabel;
    std::string ylabel;
    std::vector<double> xData;
    std::vector<std::vector<double>> yData;
    std::FILE* gnuplotPipe;

    bool closePipe();

public:
    Gnuplot(const std::string& title_, const std::string& xlabel_, const std::string& ylabel_,
            const std::vector<double>& xData_, const std::vector<std::vector<double>>& yData_);
    ~Gnuplot();

    Gnuplot(const Gnuplot&) = delete;
    Gnuplot& operator=(const Gnuplot&) = delete;
    bool plot();
};

} // namespace fre

#endif
