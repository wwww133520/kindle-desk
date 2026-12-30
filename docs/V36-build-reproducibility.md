# V36 可复现构建与工具链

## 1. 固定版本

`tools/versions.json` 是唯一版本清单；`tools/check-toolchain.mjs` 在每次
`tools/build.mjs` 开始时严格比较。若使用不同版本，构建会停止而不是生成不易
解释的候选包。

```text
Node.js      24.22.3
Python       3.12.16
Pillow       13.0.0
Zig          0.13.0
playwright   1.56.1
jsqr         1.4.0
pngjs        7.0.0
```

可在干净目录安装测试依赖：

```powershell
npm ci
npx playwright install webkit
```

`ZIG` 与 `PYTHON` 可用环境变量指向非 PATH 安装位置。工具版本与许可证见
`THIRD_PARTY_NOTICES.md`。

## 2. 生成/构建顺序

```text
config/regions/cn/cities.json
    -> tools/generate-cities.mjs -> cities.h + phone.html 内嵌目录
config/glyph-coverage.json + fonts/NotoSansCJKsc-{Regular,Bold}.otf
    -> tools/generate-glyphs.py -> src/generated/glyph.h + glyph-manifest.json
src/web/phone.html
    -> tools/generate-phone.mjs -> src/generated/phone.h
src/platform/pw4/clock.c + 核心/平台/地区 Include
    -> tools/build-arm.mjs -> build/clock + documents/desk36/clock
documents/ + LICENSE.txt + THIRD_PARTY_NOTICES.md + fonts/LICENSE.txt
    -> tools/package-arm.py -> ARM 候选 ZIP + V36-ARM.sha256
```

精确参数：

```text
zig cc -target arm-linux-musleabihf -Os -static -s -Wl,--build-id=none
  -I src/core -I src/platform/pw4 -I src/generated -I config/regions/cn
  -o build/clock src/platform/pw4/clock.c -lm
```

字形生成显式读取 `fonts/font-manifest.json` 的 SHA-256，并在写表前用字体 cmap
检查每个配置字符。旧 `glyph.h` 既不是输入也不在源码白名单内。

## 3. 确定性

- 生成器不写当前时间；`glyph.h` / `phone.h` / `cities.h` 的内容只取决于源码、
  字体、覆盖清单和固定版本 Pillow。
- ARM 链接禁用 build-id；ZIP 使用固定的 1980-01-01 时间戳、固定 Unix 权限和
  固定条目顺序。
- `build/V36-build-info.json` 不包含生成时间。
- 重跑构建后可比较 `documents/desk36/clock`、ZIP、生成头的 SHA-256；候选交付时
  以 `build/V36-ARM.sha256` 为准。候选构建与验证记录保存在
  `docs/V36-validation.md`。

## 4. 候选产物与哈希

运行 `node tools/build.mjs` 后生成：

- `build/Kindle-Desk-V36-ARM-candidate.zip`
- `build/V36-ARM.sha256`
- `build/V36-build-info.json`
- `build/clock.sha256`

ARM ZIP 只包含：

```text
documents/kindle_desk36.sh
documents/desk36/clock
documents/desk36/power.sh
documents/desk36/LICENSE.txt
documents/desk36/THIRD-PARTY-NOTICES.txt
documents/desk36/licenses/OFL-1.1.txt
```

具体字节数与最终 SHA-256 记录在 `build/V36-ARM.sha256`；不要在文档中手改哈希
而去掉清单校验。

## 5. 受控公开源码包

`python tools/package-source.py` 以显式白名单（`tools/source-whitelist.json`）
打包可移植源输入，自动排除：

- `build/`、`src/generated/`、`test-*-run*`、预览、日志、node_modules；
- 旧二进制、PDB、真实设备文件、私有密钥/配对值、备份与 Lab；
- 本机绝对路径（打包前由 `tools/audit.py` 检查）。

源码包生成后应将该 ZIP 解压到不含生成物的**独立空目录**（推荐工程之外；本次
开发受“只写 Touch36”约束，使用 `build/clean-room` 的独立空目录，且不复制
`src/generated/`、`build/`、旧 EXE/PDB 或 `node_modules/`），按 README 从零执行
`node tools/build.mjs` 与 `tests/run-all.ps1`，并比较 ARM 哈希。此项结果仍需
Codex 独立复验；仅在本工程原地重建不能替代干净目录验证。

```powershell
python tools/package-source.py
python tools/audit.py
```

`tools/audit.py` 是候选的本地静态检查，不代替 Codex 的独立发布审计。最终公开
白名单、文件条目和压缩包哈希仍需在干净环境复验后由 Codex 确认。
