# 开发与构建

## 2. 目录

```text
src/core/               渲染、便签、专注、天气/地区适配等头文件
src/platform/pw4/       PW4 入口、X11/触摸/电池/管理网络适配
src/web/phone.html      手机管理页源文件
src/generated/          自动生成的 glyph.h / phone.h（不进入公开源码包）
config/regions/cn/      地区时区、默认城市、农历、节假日与城市目录
config/regions/cn/region.h
config/glyph-coverage.json  按字号列出的字形覆盖清单
config/button-widths.json   按钮/标签宽度约束
fonts/                  官方 Noto 字体、OFL、哈希与来源清单
tools/                  生成、构建、打包和审计脚本
tests/                  原生与 Node/浏览器回归、V36 新迁移测试
scripts/                构建入口
documents/              ARM 候选包的三个运行文件及许可证
build/                  构建产物、测试桩、候选 ZIP 与证据（不进入源码包）
```

详细边界见 [架构与可移植性](V36-architecture.md)、
[构建与复现](V36-build-reproducibility.md)、
[ARM 安装与回退](V36-install-rollback.md)、
[验证记录](V36-validation.md)。

## 3. 固定工具链

版本集中在 `tools/versions.json`；构建前由 `tools/check-toolchain.mjs` 严格校验：

| 工具 | 版本 | 用途 |
|---|---|---|
| Node.js | 24.22.3 | 生成脚本、ARM 构建编排、浏览器测试 |
| Python | 3.12.16 | 字形生成与 ZIP 打包 |
| Pillow | 13.0.0 | 将开源字体栅格化为设备字形表 |
| Zig | 0.13.0 | Windows x64 测试桩与 static ARM32 musl 编译 |
| playwright / jsqr / pngjs | 1.56.1 / 1.4.0 / 7.0.0 | 仅浏览器与二维码测试 |

Chromium 测试使用测试机安装的 Microsoft Edge 通道；WebKit 由固定版本的
Playwright 提供。工具本身不随 ARM 包分发，许可证见 `THIRD_PARTY_NOTICES.md`。

## 4. 从源码构建

将 `ZIG`、`PYTHON` 指向已安装的固定版本（不在 PATH 时）：

```powershell
$env:ZIG = '<zig 0.13.0 可执行文件>'
$env:PYTHON = '<Python 3.12.16 可执行文件>'
Set-Location -LiteralPath '<kindle-desk 工程目录>'
node tools/build.mjs
```

顺序等价于：

```powershell
node tools/check-toolchain.mjs
node tools/generate-lunar.mjs
node tools/generate-cities.mjs
python tools/generate-glyphs.py
node tools/generate-phone.mjs
node tools/build-arm.mjs
python tools/package-arm.py
```

输出：

- `src/generated/glyph.h`、`src/generated/phone.h`
- `config/regions/cn/cities.h`（并同步手机页内嵌城市目录）
- `documents/desk36/clock`
- `build/Kindle-Desk-V36-ARM-candidate.zip`
- `build/V36-ARM.sha256`、`build/clock.sha256`、`build/V36-build-info.json`

字形生成器先用 OpenType cmap 验证每个所需字符存在，再读取字体并写出字形；任何
缺字或字体哈希不符都会使构建失败。`build-arm.mjs` 检查 ELF32 ARM、静态性和
无测试时钟钩子；打包脚本再检查 ZIP CRC、条目、LF 换行、ELF 与哈希。

受控源码候选包（不含生成/构建产物）：

```powershell
python tools/package-source.py
python tools/audit.py
```

输出 `build/Kindle-Desk-V36-source-candidate.zip` 与 `build/V36-source.sha256`；
`tools/source-whitelist.json` 是待 Codex 独立确认的候选白名单。审计脚本是本地
预检，不代替独立发布审计。

## 5. 测试

测试套件是 Windows x64 离线测试桩，不会读写设备。`build/test-bin` 由本工程源码
重建，不会读取旧版本的 EXE/PDB。

```powershell
npm ci
npx playwright install webkit
$env:ZIG = '<zig 0.13.0 可执行文件>'
$env:PYTHON = '<Python 3.12.16 可执行文件>'
node tools/build.mjs
pwsh -NoProfile -File tests/run-all.ps1
```

`tests/run-all.ps1` 不包含个人 `node_modules` 回退路径；依赖应位于工程根
`node_modules`，或由调用者显式设置 `NODE_PATH`。

覆盖重点：

- **V35.1 修复保留**：`focus35_test.c` 通过 `checked_close` 在收到 NULL 时使测试
  失败；`focus.h` 仅在 `focus35.dat` 实际打开时调用 `fclose(f)`，不存在文件时
  不再调用 `fclose(NULL)`。
- **原先 V35 回归**：`verify`/`day` 的三钟面 1440 分钟局刷、126 种布局、1000 次
  导航、100 次主题；便签/城市/天气/二维码/HTTP/手机浏览器 Chromium+WebKit。
- **V36 新增**：`glyph36_test.cjs` 检查所有配置字符、59 城市在 28/46 号字、全部
  直接 `text()` 字面量、按钮宽度和字体哈希；`migrate36_test.cjs` 检查 desk35
  文件级只读继承、旧文件优先、禁止项未复制、marker 防重复导入、V34.2 回退。
- 预览（可选）：`python tests/preview35.py`，使用合成夹具和 Noto 字体，输出到
  `build/previews/`。

## 6. 字体与第三方来源

设备字形仅由 `fonts/NotoSansCJKsc-Regular.otf` 与 `Bold.otf` 生成。字体来自
Noto CJK 上游，固定提交与 SHA-256 见 `fonts/font-manifest.json`；许可证原文为
`fonts/LICENSE.txt`（SIL OFL 1.1）。手机页不再指定 Microsoft YaHei。

已核实的第三方材料、工具作者及 Open-Meteo 署名要求见
[THIRD_PARTY_NOTICES.md](../THIRD_PARTY_NOTICES.md)。地区数据来源和发布前检查见
[PROVENANCE.md](../PROVENANCE.md) 和 [UNRESOLVED.md](../UNRESOLVED.md)。

## 7. 地区配置

主程序只直接依赖 `region.h` 的常量、`cities.h`、`lunar.h` 和 `calendar.h`：

```c
#define KD_REGION_TZ_OFFSET_SECONDS 28800
#define KD_REGION_WEATHER_TZ_ENC "Asia%2FShanghai"
#define KD_REGION_DEFAULT_CITY 0
```

默认构建选用 `config/regions/cn`；`KD36_REGION=<id>` 可选择 `config/regions/<id>`。
目前分离的是当地时间、默认城市、城市/农历/节假日数据，**界面文案仍是中文**，不是
完整国际化框架。新增地区步骤与边界见 [地区配置](V36-region-config.md)。

