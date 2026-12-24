# D 第二阶段交付

将本包文件按相对路径覆盖团队仓库根目录。仅包含 D 本阶段新增或修改的文件，History 和 Score.h 保持团队原版。

- Ranking.h / Ranking.cpp：20、30、40步独立前五名，降序，允许同分；本地 rankings.txt 每行 `步数 分数`，忽略非法行，缺失文件为空榜，保存保留其他档位。
- Score.cpp：先除后乘，防止单轮计分溢出。
- .gitignore：忽略 rankings.txt 与 *.exe（基线没有 .gitignore）。
- tests/check.cpp：使用正式控制器和算法接口的 assert 测试。
- docs/tests.md：实测记录、复现方法和待验收项目。

接口：`std::vector<int> loadRanking(int initialMoves);`、`bool saveScore(int initialMoves, int score);`。分数必须非负，档位必须为20、30或40。当前为单进程本地文件设计，不保证并发写入或断电原子性。

测试命令及结果见 docs/tests.md。尚未进行 Windows 窗口验收，也未推送 GitHub。
