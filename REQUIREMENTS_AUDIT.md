# Assignment comparison — December 19 integration snapshot

Source: `docs/FRE-GY6883-Fall2026-TeamProject.pdf` (six pages). This audit covers the **local copied code** plus the shared Google Slides outline inspected on December 19. It does not certify the latest GitHub state or the Brightspace video, which was not accessible here.

| Requirement | Evidence in this copy | Status |
| --- | --- | --- |
| Earnings research; sector-neutral Beat/Meet/Miss, 2% tails | `src/part1/StockGrouping.cpp`; Part 1 demo: 2,504 earnings, 90 excluded, 2,414 retained, 808/804/802 grouped | Code and local data check passed |
| Stock classes, ticker-keyed maps and price history | `src/part1/Stock.h`, `StockGrouping.h`; `Stock` has a dated adjusted-close map | Implemented |
| EODHD adjusted closes fetched into memory with libcurl | `src/part2/PriceFetcher.cpp` parses `Adjusted_close` and stores dates/prices | Implemented; live API run not verified here |
| Keep API token out of submitted files | Token files omitted from this clean copy and excluded by `.gitignore` | Copy is clean; inspect final archive and GitHub separately |
| Day 0 from observed time, ONNX when unknown, 65% threshold, IWV calendar | `src/part2/Day0.cpp`, `TradingCalendar.cpp`, `AnnouncementTimingModel.cpp` | Implemented; model runtime result not verified here |
| N input from 30 to 60 and 2N+1 price days | `src/part4/FinalProject.cpp` validates N; `src/part2/PriceFetcher.cpp` builds windows | Implemented; full live run not verified |
| Log returns, IWV benchmark, AR, AAR, CAAR | `src/part3/QuantMath.cpp`, `EventStudy.cpp` | Calculation test passed |
| 30 stocks with replacement, 1,000 bootstrap samples, 3 groups | `src/part3/Bootstrap.h` and `Bootstrap.cpp` | Bootstrap test passed |
| E[AAR], AAR STD, E[CAAR], CAAR STD in a 3-group, 4-column matrix | `src/part3/Bootstrap.cpp`, `StudyResult::resultMatrix` | Bootstrap test passed; result matrix shape 3 × 4 × days |
| t-statistics and 95% confidence intervals for AAR and CAAR | `src/part3/Statistics.cpp`; `src/part4/FinalProject.cpp` prints both tables | Calculation test passed; full output not verified |
| Sector summary and ALL row | `src/part1/StockGrouping.cpp`; Part 1 demo output | Data check passed |
| Gnuplot E[CAAR] of three groups using X11 | `src/part4/GnuPlot.cpp` requests `x11`; `FinalProject.cpp` includes Avg CAAR plot | Code present; live display not verified |
| Required menu has six options | Current `FinalProject.cpp` shows **ten** choices, including four plots and price diagnostics | **Mismatch:** confirm whether the professor accepts extras or reduce to six; update demo slide to match |
| Present design/UML, class structures, outputs and discussion | Shared slide outline has design, outputs and findings; its UML image should be visually checked | Mostly present; final PPTX export and diagram check pending |
| AI usage and validation note in major deliverables | `FinalProject.cpp` has an AI assistance comment; `README.md` has a validation note; shared slide outline has no explicit AI-use note | **Presentation note still needed** |
| Deliver PPT, source and Makefile; remove `.o` and executables | Organized copy has sources, Makefile, inputs, model and runtime; no token, `.git`, `.o` or executable after `make clean` | Code copy clean; **latest PPTX must be exported and included** |

The PDF's calculation paragraph mentions 1,000 bootstrap samples but also says “E[AAR] and E[CAAR] of 40 samplings.” The code uses all 1,000 for means and standard deviations. Ask the instructor which wording governs if this is questioned; do not silently change the calculation right before submission.

## What was actually tested here

- `make -n FinalProject`: all four source modules appear in one link command.
- `make Part1Demo TestCalculations TestBootstrap`: all three targets compile.
- Part 1 demo: 2,504 earnings; 2,414 retained; 90 excluded; Beat 808, Meet 804, Miss 802.
- Calculation test: passed.
- Bootstrap test: passed; result matrix `3 x 4 x 60` for its N=30 fixture.
- `g++ -fsyntax-only` on all project `.cpp` files: passed after a `std::move` qualification.
- The full app was not linked on macOS because the included ONNX Runtime library is Linux `.so`. Live price requests and X11 plotting were not run here.
