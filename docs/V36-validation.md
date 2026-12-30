# V36 构建与测试验证记录

日期：2026-12-30（Asia/Shanghai）  
主机：Windows x64 开发机；**未连接或操作 Kindle、备份、个人数据；未上传/创建远程仓库。**

本记录是候选的本地验证，不是 Codex 独立发布审计，也不是 PW4 真机验收。

## 1. 工具链

实际使用版本与 `tools/versions.json` 完全一致，构建前检查通过：

```text
Node.js  24.22.3
Python   3.12.16
Pillow   13.0.0
Zig      0.13.0
playwright 1.56.1 / jsqr 1.4.0 / pngjs 7.0.0
```

Chromium 测试使用 Microsoft Edge 通道；WebKit 使用 Playwright WebKit。
测试依赖仅作开发/测试用途，不在 ARM 包内。

## 2. 构建结果

`node tools/build.mjs` 从源码/开源字体重新生成所有产物；连续构建两次，ARM
可执行与 ZIP 哈希一致。`build/V36-ARM.sha256` 是机器可校验清单。

| 文件 | 字节 | SHA-256 |
|---|---:|---|
| `documents/desk36/clock` | 954,372 | `4F4500ABE803D8AC7BD00B47078FA0637D4CAF738C9BBC04700831CDC4EB478D` |
| `documents/kindle_desk36.sh` | 461 | `7E8309BDAFE1E6C90F6D3CC99C0817F1486B2BEAF6363C666B0D132F7F84BFB1` |
| `documents/desk36/power.sh` | 799 | `391F51DCE4DA4D86E779D024194656517C02DC9B55FE6AA2FB7F54889D99DE10` |
| `build/Kindle-Desk-V36-ARM-candidate.zip` | 269,166 | `9F6F38EF739C1BE7D2EF85FD6193C7BC4839AF6BEF87281F05459A4327E9152F` |

ZIP 内仅允许的 6 个条目见 `docs/V36-install-rollback.md` 和
`build/V36-ARM.sha256`。ELF 检查通过：32 位小端 ARM、static、无
`PT_INTERP/PT_DYNAMIC`、无测试钩子 `KD32_NOW`。候选包不含设备数据、日志、
配对码、旧版本目录或 Lab 内容。

字体（SHA-256）：

- Regular：`2c76254f6fc379fddfce0a7e84fb5385bb135d3e399294f6eeb6680d0365b74b`
- Bold：`b5f0d1a190a7f9b43c310a8850630af12553df32c4c050543f9059732d9b4c0a`

字形：889 个 glyph、69,361 条 ink 行；字号分布为
260/318/86/58/46/36/28 = 11/11/14/46/213/312/282（含新增来源署名用字后
28 号总计为 282）。`src/generated/glyph.h` 来源注记为
`tools/generate-glyphs.py` + Noto Sans CJK SC；旧 Windows glyph 表未作为输入。

## 3. 完整测试结果

`tests/run-all.ps1` 从本工程源码重建全部测试桩后执行；原始输出
`build/V36-tests.txt` 共 176 行、146 条 PASS，最后为
**`ALL V36 TESTS PASS`**。测试数据全部是合成夹具。

| 套件 | 结果 | 重点 |
|---|---|---|
| `verify.exe` | PASS | 旧专注/喝水/久坐/30 天/1000 次导航/100 次主题/126 布局边界 |
| `day.exe` | PASS | 三钟面各 1440 分钟、周期全刷、逐像素面板；峰值局刷面积 7.48% / 6.15% / 2.57% |
| `focus35_test.exe` | PASS | V35.1 空指针修复回归；暂停/提前结束/跨日/重启/重复计数/损坏文件 |
| `pure35_test.exe` | PASS | 下班纯钟、周末/节假日/补班、手动返回、提醒与退出路径 |
| `glyph36_test.cjs` | PASS | 7 个字号配置、59 城市、53 个直接 `text()` 字面量、24 个宽度约束、字体哈希/无 Windows 字体引用 |
| `api35_test.cjs` | PASS | K/X、V/F、409/400/507、持久化、损坏配置回退 |
| `weather35_test.cjs` | PASS | 城市 URL、旧请求丢弃、缓存隔离、首页/天气页像素 |
| `qr35_test.cjs` / `qr_screen35_test.cjs` | PASS | 编码器/真实渲染帧二维码、无配对码、浅/暗主题、关闭后无码 |
| `http35_test.cjs` | PASS | 真实 `service.h` GET/POST、手机页逐字节、403/409、管理生命周期清理 |
| `migrate36_test.cjs` | PASS | desk35 只读继承、已有文件优先、禁止项不复制、marker 防重复、V34.2 回退 |
| `qa32.cjs` / `sort.cjs` | PASS | 手机便签/冲突/重连/工作时间及 100 次排序持久化 |
| `phone35_test.cjs`（Chromium + WebKit） | PASS | 城市确认、纯钟、专注统计、断开/重配、默认恢复（两个引擎各 10 组） |

特别保留：`tests/native/focus35_test.c` 与 V35.1 基线测试逐字节一致
（SHA-256 `1FCAFA1298F6CB7CF5A63C4A12F91D7572900962D66CFEDCF9665A7BF5AB870E`），
包含 NULL 关闭检查；`src/core/focus.h` 相对 V35.1 只把时区数字替换为等值
`KD_REGION_TZ_OFFSET_SECONDS`（28800），空指针修复未回退。

## 4. 干净目录复建

在 `build/clean-room/` 下解压 `Kindle-Desk-V36-source-candidate.zip` 至空目录，
不复制 `src/generated/`、`build/`、旧 EXE/PDB、测试运行目录或 `node_modules/`；
构建阶段通过环境变量使用已固定的外部工具链。结果：

- 生成、ARM 编译、打包与审计全部通过；
- 该空目录重建的 `documents/desk36/clock` 与主工程一致：
  `4F4500ABE803D8AC7BD00B47078FA0637D4CAF738C9BBC04700831CDC4EB478D`；
- 重建的 ZIP 与主工程一致：
  `9F6F38EF739C1BE7D2EF85FD6193C7BC4839AF6BEF87281F05459A4327E9152F`；
- 同一空目录执行 `tests/run-all.ps1` 全部通过，原始输出
  `build/clean-room/clean-room-tests.txt` 最后为 `ALL V36 TESTS PASS`。
- 另在该空目录执行 `npm ci --ignore-scripts --registry=https://registry.npmjs.org`
  安装锁文件固定的 playwright 1.56.1 / jsqr 1.4.0 / pngjs 7.0.0，并清除
  `NODE_PATH` 后再跑全套测试，仍全部通过；结果记录
  `build/clean-room/clean-room-npm-ci.txt` 与同一份 `clean-room-tests.txt`。

这是同机空目录复建；仍建议 Codex 在独立环境复验，不能替代真机。

## 5. 预览与人工复查

`python tests/preview35.py` 使用合成夹具与 Noto 字体渲染到 `build/previews/`
（不进入源码包）；已人工查看首页、天气页、手机页和三钟面/专注/纯钟预览：

- 中文无缺字，三钟面及按钮文字在框内；
- 首页/天气页均显示 Open-Meteo 署名，首页署名位于天气块内，不与工作进度重叠；
- 手机页底部显示 “Weather data by Open-Meteo.com（CC BY 4.0）” 链接。

自动宽度检查的 24 项均在可用宽度内；例如“首页”72/150、“再来一轮”144/360、
“返回桌面”144/480、“关闭管理”144/315、“乌鲁木齐”184/260（宽/可用）。

## 6. 本地静态审计

`python tools/package-source.py` 与 `python tools/audit.py` 通过：

- 显式白名单候选源码包不含 `build/`、`src/generated/`、`node_modules/`、
  可执行文件/PDB/截图/日志/数据文件；
- 源码文本不含本机盘符、用户目录、私有 node_modules 路径或 Windows 字体名；
- 开源字体哈希、OFL 原文、ARM ZIP 条目/静态 ELF/哈希、源码 ZIP 条目/哈希通过。

最终源码包 SHA-256 以 `build/V36-source.sha256` 为准；Codex 必须独立复核白名单、
历史和 ZIP 内容后才能公开发布。

## 7. 未验证/未完成

- **没有 V36 的 PW4 真机或 ARM 模拟器运行**：墨水屏局刷观感、触摸、电池/Wi-Fi、
  休眠退出、iptables、实体相机扫码和长时稳定仍需真机。
- 地区数据来源见 `PROVENANCE.md`。
- 原创代码采用 MIT。商业使用前请核实天气服务授权。
- Codex 独立发布审计、最终发布白名单、正式发布/远程仓库未执行。
