# Third-party notices / 第三方来源与许可

核对日期：2026-12-30。此文件只声明已核对到的许可事实；**未核对来源的旧数据
不在此处被宣称为已授权**，详见 `PROVENANCE.md` 与 `UNRESOLVED.md`。

## 1. 随源码分发的字体

### Noto Sans CJK SC Regular / Bold

- 文件：`fonts/NotoSansCJKsc-Regular.otf`、`fonts/NotoSansCJKsc-Bold.otf`
- 作者/版权（字体 name 表中读取）：`© 2014-2021 Adobe (http://www.adobe.com/)`
- 上游：<https://github.com/notofonts/noto-cjk>
- 固定提交：`f8d157532fbfaeda587e826d4cd5b21a49186f7c`
- 发布线：`Sans2.004`
- 许可证：**SIL Open Font License 1.1 (OFL-1.1)**
- 许可证原文：`fonts/LICENSE.txt`
- 来源与 SHA-256：`fonts/font-manifest.json`

未修改 OTF 字体文件。项目只使用该字体生成设备字形位图；不把 Noto 作为独立
商品出售，不把修改后的字形宣称为 Noto 官方字体。OFL 许可证和版权声明随源码与
ARM 安装包一起分发。

## 2. 天气数据服务（运行时网络请求）

- 服务：**Open-Meteo**，<https://open-meteo.com/>
- 接口：`https://api.open-meteo.com/v1/forecast`
- 数据许可：**CC BY 4.0**，<https://creativecommons.org/licenses/by/4.0/>
- 署名要求：显示位置旁应提供 “Weather data by Open-Meteo.com” 链接，
  <https://open-meteo.com/en/licence>
- 条款：免费 API 面向非商业用途，附带调用频率上限；商业用途需要相应订阅/授权。
  <https://open-meteo.com/en/terms>
- 本版改动：设备天气右栏与手机管理页增加了 “天气数据 Open-Meteo.com” 署名/链接。

Open-Meteo 服务端源码采用 AGPLv3，但本工程只在设备上通过系统 `/usr/bin/curl`
调用其远程 HTTP API，没有复制、链接或修改其服务器代码。Kindle 系统 curl 不由
本工程重新分发，属于目标设备运行时环境。

**注意：** 部署者应遵守服务的非商业使用条款；天气数据的归属不能转让，
公开版本不得移除上述署名。

## 3. 构建与测试工具（不随 ARM 包分发）

| 组件 | 固定版本 | 许可 | 上游 |
|---|---|---|---|
| Node.js | 24.22.3 | MIT | <https://github.com/nodejs/node> |
| Python | 3.12.16 | Python Software Foundation License 2.0 | <https://www.python.org/> |
| Pillow | 13.0.0 | HPND / MIT-CMU | <https://github.com/python-pillow/Pillow> |
| Zig | 0.13.0 | MIT | <https://github.com/ziglang/zig> |
| Playwright | 1.56.1 | Apache-2.0 | <https://github.com/microsoft/playwright> |
| jsQR | 1.4.0 | Apache-2.0 | <https://github.com/cozmo/jsQR> |
| pngjs | 7.0.0 | MIT | <https://github.com/pngjs/pngjs> |
| Microsoft Edge / Playwright WebKit | 测试机已安装版本 | 各自协议 | 浏览器仅用于测试，不随包分发 |

这些工具用于源码生成、交叉编译、离线测试或浏览器测试，其许可证文本随各自
发行版提供。固定版本与用途见 `tools/versions.json` 和 `package.json`。

## 4. 素材与原创声明边界

- 设备图标（退出箭头、天气符号、电池/信号、导航等）由 C 源码的线段/像素绘制，
  **没有第三方图片或图标字体文件**。
- 手机管理页没有外部字体、图片、脚本或 CSS CDN；字体使用本机系统字体栈。
- 不包含 Kindle Desk Lab 或其素材。

## 5. 城市与日历

City coordinates © [GeoNames](https://www.geonames.org/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
The 2026-12-30 cities15000 extract was filtered to 59 Chinese cities, linked to existing local IDs and rounded to three decimal places. Names are displayed in Chinese. GeoNames does not endorse this project.

坐标来自 [GeoNames 下载目录](https://download.geonames.org/export/dump/)，按原设置编号筛选和排序，保留 geonameId。农历由 Node.js Intl 计算，节假日和日历校核的出处见源码包 PROVENANCE.md。
