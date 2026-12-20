# FRE-GY 6883 Team Project — organized integration copy

This folder is an **independent copy** of the project files supplied on December 19. It does not change the WeChat source folder or push to GitHub. Open this folder itself as the VS Code workspace and run commands from its root.

## Where the parts are

| Presentation part | Directory | Main responsibility |
| --- | --- | --- |
| Part 1 | `src/part1/` | Earnings CSV, sector lookup, outlier removal, Beat/Meet/Miss grouping, `Stock` |
| Part 2 | `src/part2/` | EODHD prices, IWV trading calendar, ONNX timing, Day 0, price windows |
| Part 3 | `src/part3/` | Returns, vector/matrix arithmetic, 1,000 bootstrap runs, statistics |
| Part 4 | `src/part4/` | `FinalProject.cpp` menu and `GnuPlot` |

Shared inputs are under `data/` and `model/`. The Linux ONNX Runtime headers and libraries are under `third_party/onnxruntime/`. Example/test drivers are under `tests/`. The assignment PDF and original Part 1 notes are under `docs/`.

The Makefile builds one `FinalProject` executable from all four parts. `main()` is in `src/part4/FinalProject.cpp`. It reads the earnings and sector CSVs, creates the three stock groups, and starts the menu. The price retrieval and study run when menu option 1 is selected.

## Build and run on the course Ubuntu/AWS machine

```sh
make
EODHD_TOKEN_FILE=/path/to/your/local/api_token.txt ./FinalProject
```

Use a working EODHD token in a file outside this folder, or create `api_token.txt` locally at the project root. Both `api_token.txt` and `test_token.txt` are excluded by `.gitignore`; they are not part of this copy. The supplied ONNX Runtime library is for Linux, so the full program cannot be linked against it on this Mac. `make setup` can reinstall the Linux ONNX Runtime dependency on a supported Ubuntu machine if needed. The chart requires `gnuplot` with X11 available.

To check the independently runnable components:

```sh
make Part1Demo TestCalculations TestBootstrap
./Part1Demo data/Russell3000EarningsAnnouncements_Q2_2026.csv data/holdings/iShares-Russell-3000-ETF_fund.csv
./TestCalculations
./TestBootstrap
make clean
```

## Submission hygiene

Run `make clean` before packaging. Check the archive contents so that it includes the latest PowerPoint presentation, source files, headers, Makefile, inputs and ONNX model, and excludes `.git/`, API tokens, object files and project executables. Do not use the older PowerPoint file as the final deck without checking it against the shared Google Slides presentation.

## AI use and validation

The supplied `FinalProject.cpp` states that Codex assisted with integration and testing. The course ONNX model is used for unknown release times. In this organized copy, the Part 1 demonstration, Part 3 calculation test and bootstrap test were run successfully on macOS; source syntax across all four parts was also checked. Live EODHD retrieval, the full Linux link/run, X11 plotting and all presentation claims still require validation on the team's Ubuntu/AWS machine. Review this note with the team and include the course-required disclosure in the final deliverables.

See `REQUIREMENTS_AUDIT.md` for the requirement-by-requirement comparison.
