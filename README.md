# 宝石消消乐

数据结构综合实训第 16 组。Windows 单机游戏，棋盘为 6×6，共 5 种宝石。

## 运行与操作

解压后从可写目录启动 GemTeam.exe。默认每局 30 步。

- 按 M 在 30、20、40 步之间循环切换。只有开局未走步或结算后才能切换。
- 按 H 高亮首轮能消除最多宝石的一组交换，不消耗步数。
- 依次单击上下或左右相邻的两格。横向或纵向至少三个同色宝石相连即可消除。无效交换会回弹。
- 每次有效交换扣一步。每轮得分为去重后的消除格数 × 10 × 本次交换中的轮次。连消从第 2 轮起加倍计分，第 3 轮为三倍，依此类推。
- 点击“撤销”恢复上一步。点击“重新开始”保留档位并清空分数与撤销记录。

步数用完后仍能撤销。此时重开、切换档位或退出会保存成绩。各档分别保留前五名，允许同分。榜单存放在启动时工作目录的 rankings.txt，首次运行无需准备文件。请从同一目录启动以读取原榜单。

## 从源码构建

已用 Windows x64、MinGW-w64 g++ 14.2.0、C++17 验证。在含 main.cpp 的目录打开 PowerShell，确保 g++ 在 PATH 中。

~~~powershell
g++ -std=c++17 -Wall -Wextra -pedantic -static *.cpp -o GemTeam.exe -lgdi32 -luser32
if ($LASTEXITCODE -eq 0) { .\GemTeam.exe }
~~~

## 自动测试

测试程序有独立入口，需保留 assert 断言。用例和窗口验收见 [测试记录](docs/tests.md)。

~~~powershell
g++ -std=c++17 -I. tests/check.cpp Board.cpp GameController.cpp MatchEngine.cpp Eliminate.cpp Score.cpp History.cpp Ranking.cpp -o check.exe
if ($LASTEXITCODE -eq 0) { .\check.exe }
~~~
正式游戏每次开局、重开或切换模式都会重新取随机种子。局内补充宝石和无解重排沿用本局随机数生成器。撤销恢复随机状态，重走同一步可得到相同结果。自动测试显式指定种子 42。
