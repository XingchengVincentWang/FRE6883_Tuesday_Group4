# Part 1：财报数据、行业分组与 Sector Summary

这份文档说明团队项目 Part 1 的当前实现，供组员阅读接口、整合模块和准备展示。代码采用 C++14，所有类型和函数位于 `namespace fre`。

## 1. Part 1 做什么

输入是 2026 年第二季度财报数据和 iShares Russell 3000 ETF 持仓数据。程序先按 ticker 找到每只股票的 sector，然后在**每个 sector 内**按照 earnings surprise 排序、剔除两端各 2% 的股票、将其余股票分为 Beat、Meet、Miss。输出是三个 `std::map<std::string, Stock>` 和逐 sector 的统计表。Part 2 从分组结果中抽样，Part 3 补充股价及 Day 0，Part 4 调用统计表的打印函数。

## 2. 当前文件结构

```text
teamproject-group-1/
├── Russell3000EarningsAnnouncements_Q2_2026.csv  财报输入
├── iShares-Russell-3000-ETF_fund.csv          ticker 与 sector 输入
├── EarningsData.h / EarningsData.cpp          读取、校验财报 CSV
├── SectorData.h / SectorData.cpp              读取 ETF 持仓 CSV
├── Stock.h / Stock.cpp                        一只股票及其财报、价格信息
├── StockGrouping.h / StockGrouping.cpp        分组、计数、打印汇总
├── examples/Part1Demo.cpp                     Part 1 独立演示入口
└── PART1_readme.md                           本文档
```

项目的正式 `main.cpp` 和 Makefile 由整合模块接入。演示入口单独放在 `examples/`，避免与正式 `main()` 混在一起。

### 头文件依赖与类型关系

`#include` 表示编译时需要看到另一个头文件的声明；它与“对象内部保存了什么”是两回事。当前依赖关系如下：

```text
EarningsData.h  ──定义──> EarningsRecord（一行原始财报）
SectorData.h    ──声明──> loadSectorCsv()（独立的 ticker→sector 读取接口）
Stock.h         ──前向声明──> EarningsRecord
Stock.cpp       ──包含──> Stock.h、EarningsData.h（构造函数需要读取财报字段）
StockGrouping.h ──包含──> EarningsData.h、Stock.h
                    └──定义 SectorSummary、GroupAssignment、GroupingResult
```

`Stock.h` 中的 `struct EarningsRecord;` 只是前向声明，因为构造函数参数是 `const EarningsRecord&`；真正访问其字段的 `Stock.cpp` 才包含完整的 `EarningsData.h`。`Stock` 从 `EarningsRecord` **复制所需字段**，并不在内部保存一个 `EarningsRecord`，也没有继承它。

`GroupingResult` 则实际保存三个 `std::map<std::string, Stock>`、一个 `std::map<std::string, GroupAssignment>`、一个 `std::map<std::string, SectorSummary>` 和汇总计数 `allTotals`。这里是结构体包含成员的关系，并非继承关系。其他模块只需包含相应 `.h`，编译时还必须一起链接对应 `.cpp`；不要在自己的文件里 `#include` 这些 `.cpp`。

## 3. 输入字段

财报 CSV 的表头及程序字段对应如下。日期以 `YYYY-MM-DD` 字符串保存。

| CSV 列 | `EarningsRecord` / `Stock` 字段 | 类型 | 含义 |
| --- | --- | --- | --- |
| `ticker` | `ticker` | `std::string` | 股票代码，作为分组 map 的 key |
| `date` | `announcementDate` | `std::string` | 财报公布日期 |
| `period_ending` | `periodEnding` | `std::string` | 对应会计期结束日期 |
| `estimate` | `estimatedEPS` | `double` | 预期 EPS |
| `reported` | `reportedEPS` | `double` | 实际 EPS |
| `surprise` | `surprise` | `double` | 分组排序所用的 earnings surprise |
| `surprise%` | `surprisePercentage` | `double` | CSV 原有的百分数数值，如 `9.4595` 表示 9.4595% |
| `report_time` | `reportTime` | `std::string` | 原始公告时段；当前文件出现 `BeforeMarket`、`AfterMarket`、`Unknown` |

ETF 持仓 CSV 取 `Ticker` 和 `Sector` 两列，形成 `ticker → sector` 的 map。当前文件有 2576 条持仓记录；2504 条财报记录全部找到 sector。查不到或 sector 为空时，分组代码将其放入 `Unknown`。

## 4. `Stock` 类

`Stock.h` 中的私有字段包括上表的十项，以及 `day0_` 和 `adjustedCloses_`。其中 `adjustedCloses_` 是 `std::map<std::string, double>`，表示 `交易日期 → 调整后收盘价`。

`Stock(const EarningsRecord&)` 从一条财报记录构造对象。Part 1 在分组时调用 `setSector()`、`setGroup()`；Part 3 之后调用 `setDay0()`、`setAdjustedClose()`。各模块用 `getTicker()`、`getSector()`、`getGroup()`、`getSurprise()` 等 getter 读取数据。字符串 getter 返回 `const std::string&`，数值 getter 返回 `double`。

对象刚构造时，sector 默认为 `Unknown`，group 和 Day 0 尚未确定，价格历史为空。`Stock` 没有默认构造函数：向 `map<string, Stock>` 插入对象时使用 `emplace()`，查找已有对象时使用 `at()` 或 `find()`。

## 5. 函数与数据流

```text
loadEarningsCsv(财报文件名)
    → vector<EarningsRecord>

loadSectorCsv(持仓文件名)
    → map<string, string> sectorByTicker

groupEarnings(earnings, sectorByTicker)
    → GroupingResult
       ├── beatStocks / meetStocks / missStocks : map<string, Stock>
       ├── assignments : map<ticker, {sector, group}>
       ├── sectorSummary : map<sector, SectorSummary>
       └── allTotals : SectorSummary

printSectorSummary(grouped, std::cout)
    → 在终端打印各 sector 和 ALL 行
```

`SectorSummary` 的字段是 `total`、`retained`、`excluded`、`beat`、`meet`、`miss`，类型均为 `std::size_t`。`total` 是该 sector 的原始财报股票数；`excluded` 是按两端 2% 剔除的数量；`retained = total - excluded = beat + meet + miss`。`allTotals` 是各行业计数之和。

分组函数内部暂时用指向 `EarningsRecord` 的指针排序，避免反复复制整条记录；返回的三个 map 保存各自的 `Stock` 对象，不依赖这些临时指针的生命周期。

## 6. 分组规则

1. 按 sector 将股票分别放入容器；没有匹配的 sector 使用 `Unknown`。
2. 在每个 sector 内按 `surprise` **降序**排序；surprise 相同则按 ticker 排序，使结果确定。
3. 对有 `n` 只股票的 sector，每端剔除 `n / 50` 只，即 2% **向下取整**。剔除的股票不会进入三组 map。
4. 将保留的股票按排序分为三段。若不能整除 3，多出的股票依次分给 Beat、Meet；其余进入 Miss。组名严格使用 `"Beat"`、`"Meet"`、`"Miss"`。
5. 逐 sector 累加统计，最后得到 `ALL`。约定的组序号是 Beat=0、Meet=1、Miss=2；当前 Part 1 使用组名字符串，序号由 Part 2 统一映射。

例如 Communication 原有 108 只，每端剔除 `108 / 50 = 2` 只，保留 104 只，分成 Beat 35、Meet 35、Miss 34。

## 7. 如何独立运行 Part 1

在团队项目根目录执行：

```bash
g++ -std=c++14 -Wall -Wextra -Werror -I. \
  EarningsData.cpp SectorData.cpp Stock.cpp StockGrouping.cpp \
  examples/Part1Demo.cpp -o /tmp/part1_demo

/tmp/part1_demo \
  Russell3000EarningsAnnouncements_Q2_2026.csv \
  iShares-Russell-3000-ETF_fund.csv
```

结果显示在 VS Code 的 Terminal。真实数据检查得到：财报 2504 条，持仓 2576 条，保留 2414 只、剔除 90 只；Beat 808、Meet 804、Miss 802。每个 sector 都满足 `total = retained + excluded` 和 `retained = beat + meet + miss`。

## 8. 队友怎么接着用

如果你在写主程序，先传入两个 CSV 文件名，得到分组结果：

```cpp
#include "EarningsData.h"
#include "SectorData.h"
#include "StockGrouping.h"
#include <iostream>

auto earnings = fre::loadEarningsCsv(earningsFile);
auto sectors = fre::loadSectorCsv(holdingsFile);
fre::GroupingResult grouped = fre::groupEarnings(earnings, sectors);
```

这里的 `earningsFile` 和 `holdingsFile` 是文件路径。`grouped.beatStocks`、`grouped.meetStocks`、`grouped.missStocks` 保存了分好组的全部股票。下面以 Beat 组为例，另外两组的用法一样：

```cpp
for (auto& entry : grouped.beatStocks) {
    fre::Stock& stock = entry.second;
    std::cout << entry.first << ": " << stock.getSector() << '\n';
}
```

- **Part 3**：直接更新这三个 map 里的 `Stock`，用 `setDay0()` 和 `setAdjustedClose()` 补数据。如果另外复制一份，价格不会自动回到 `grouped` 里。
- **Part 2**：等价格补齐后，从三个 map 中各抽 30 只做 Bootstrap。Part 1 给的是全部候选股票，没有提前抽样。
- **Part 4**：用 `fre::printSectorSummary(grouped, std::cout)` 打印行业统计；展示单只股票时可以调用它的 getter。

我们还需要统一一个分组口径：现在的代码按**每个行业内的 surprise 排名**平均分三组，因此 Miss 不一定代表负 surprise。用现有数据运行时，Miss 组有 202 只股票的 surprise 非负。另外，`Other` 行业只有 NAVI 一只，无法同时分出三组。
