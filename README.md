<p align="center"><img src="assets/logo.png" width="72" alt="Kindle Desk"></p>
<h1 align="center">Kindle Desk</h1>
<p align="center">让闲置的 Kindle 成为桌上的时钟、日历和便签板。</p>

[English](README.en.md) · [安装与回退](docs/V36-install-rollback.md) · [源码构建](docs/BUILD.zh-CN.md) · [安全说明](SECURITY.md)

![Kindle Desk](assets/cover.png)

[下载 PW4 安装包](https://github.com/wwww133520/kindle-desk/releases/tag/v1.0.0)

**适用于已越狱的 Kindle Paperwhite 4。** 看板在 Kindle 上独立运行，电脑关机后仍可使用。时钟、日历和已有便签离线可用。天气需要联网，手机管理需要同一局域网。

> v1.0.0 正式版 · 已在越狱的 Kindle Paperwhite 4 上通过真机功能测试 · 中文界面 · 北京时间 · 支持中国大陆 59 个城市。封面为生成的场景效果图。下方界面由程序渲染，使用示例数据，城市名统一显示为「本地」。

## 轻点时间，切换三种钟面

| 极简数字 | 翻页时钟 | 指针时钟 |
|:---:|:---:|:---:|
| [![极简数字](assets/digital.png)](assets/digital.png) | [![翻页时钟](assets/flip.png)](assets/flip.png) | [![指针时钟](assets/analog.png)](assets/analog.png) |

在「设置 → 首页布局」调整时钟与天气、日期与工作进度、手机便签的顺序，也可以隐藏不常用的部分。点击预览图可查看原图。

## 用手机写便签，在 Kindle 上勾选

<img align="right" src="assets/phone.png" width="155" alt="手机便签排序">

1. 打开「待办 → 手机管理」，用手机扫描屏幕上的二维码。
2. 输入单独显示的配对码。添加便签，拖动调整同组顺序，或把重要事项置顶。
3. 在 Kindle 上点「完成」，也可以点「稍后」，10 分钟后再提醒。
4. 编辑结束后关闭管理。会话最长 10 分钟。

配对页面也能修改城市、工作时间和重要日期。二维码只包含地址，手机与 Kindle 通过明文 HTTP 通信，请只在可信网络使用。

<br clear="all">

## 从上班到下班

| 七日天气 | 农历日历 | 工作进度 |
|:---:|:---:|:---:|
| [![七日天气](assets/weather.png)](assets/weather.png) | [![农历日历](assets/calendar.png)](assets/calendar.png) | [![工作进度](assets/progress.png)](assets/progress.png) |

| 专注计时 | 下班纯时钟 |
|:---:|:---:|
| [![专注计时](assets/focus.png)](assets/focus.png) | [![下班纯时钟](assets/evening.png)](assets/evening.png) |

工作进度会扣除午休，按 2026–2027 年中国大陆放假调休安排计算。开启「下班纯钟」后，非工作时段显示大时钟，轻点「返回桌面」可临时回到看板。

## 安装与回退

1. 确认已有脚本启动器，退出旧版并备份 Kindle 用户盘中的看板文件。
2. 将 ARM 安装包中的 `documents` 合并到用户盘根目录。源码包需要先编译。
3. 安全弹出，启动 **Kindle Desk V36**。长按右上角 3 秒退出。
4. 首次使用会从旧版目录复制缺失的数据。已有 V36 的用户共用 `desk36`，回退前先保存新记录，再恢复备份。

## 构建与贡献

按 [工具版本](tools/versions.json) 配置环境。浏览器测试使用 Windows、PowerShell 7、Edge 和 WebKit。[构建步骤](docs/BUILD.zh-CN.md) · [贡献指南](CONTRIBUTING.md) · [版本记录](CHANGELOG.md)

```sh
python -m pip install -r requirements.txt
npm ci
npx playwright install webkit
npm run build
npm test
```

天气来自 [Open-Meteo](https://open-meteo.com/)，免费接口限非商业使用。城市坐标来自 [GeoNames](https://www.geonames.org/)。[第三方许可](THIRD_PARTY_NOTICES.md) · [数据来源](PROVENANCE.md) · [已知限制](UNRESOLVED.md)

原创代码采用 [MIT 许可证](LICENSE.txt)。本项目与 Amazon 无隶属关系。
