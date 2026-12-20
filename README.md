# FRE-GY 6883 Tuesday Group 4 — Team Project

This project was organized from the team files supplied on December 19. The original WeChat files were left unchanged. Open this folder itself as the VS Code workspace and run commands from its root.

## Where the parts are

| Presentation part | Directory | Main responsibility |
| --- | --- | --- |
| Part 1 | `src/part1/` | Earnings CSV, sector lookup, outlier removal, Beat/Meet/Miss grouping, `Stock` |
| Part 2 | `src/part2/` | EODHD prices, IWV trading calendar, ONNX timing, Day 0, price windows |
| Part 3 | `src/part3/` | Returns, vector/matrix arithmetic, 1,000 bootstrap runs, statistics |
| Part 4 | `src/part4/` | `FinalProject.cpp` menu and `GnuPlot` |

Shared inputs are under `data/` and `model/`. The Linux ONNX Runtime headers and libraries are under `third_party/onnxruntime/`. Example/test drivers are under `tests/`. The assignment PDF is under `docs/`. The team's presentation PDF and PowerPoint are under `slide/`.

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

On Ubuntu, run `make TestMenuSmoke` to build the complete program and check that
the Part 4 menu can display the sector summary and exit without using the API.
The graphical X11 plot still needs a manual demonstration.

## Submission hygiene

The instructor requires one team submission from the team leader. The first submission is due three days before the presentation; a final submission can be made on presentation day after communicating with the instructor. Use the assigned Classroom 50 team and verify the repository URL with the team leader: this checkout's remote ends in `group-1`, while the presentation calls this team Group 4.

Before packaging, keep the PowerPoint at 10–15 total slides, including hidden slides, and re-export the matching PDF. The current files in `slide/` contain 16 slides/pages, so the package check will fail until the team revises them. Speaker notes are already present in the PowerPoint; review them with the team.

```sh
make submission-check
make submission
```

`make submission` creates and verifies `dist/TeamProjectSubmission_Team_4.zip`. The allowlist includes the team's C++ sources, headers, test and packaging sources, Makefile, data, ONNX model, presentation files, README, and setup script. It excludes `.git/`, API tokens, object files, executables, and compiled ONNX shared libraries. On Ubuntu, run `make setup` before `make` after extracting the package; that step downloads the required ONNX Runtime library. The team leader should extract the ZIP once to verify it and then submit it. The assignment PDF and this internal audit are not included in the ZIP.

For the presentation, demonstrate the program first, then show the slides. Keep the live demonstration and presentation within 20 minutes, and have every team member present and prepare for an individual written code/slide question.

## AI use and validation

The supplied `FinalProject.cpp` states that Codex assisted with integration and testing. The course ONNX model is used for unknown release times. In this organized copy, the Part 1 demonstration, Part 3 calculation test and bootstrap test were run successfully on macOS; source syntax across all four parts was also checked. Live EODHD retrieval, the full Linux link/run, X11 plotting and all presentation claims still require validation on the team's Ubuntu/AWS machine. Review this note with the team and include the course-required disclosure in the final deliverables.

See `REQUIREMENTS_AUDIT.md` for the requirement-by-requirement comparison.
