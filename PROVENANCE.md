# 数据来源与重建

## 城市目录

城市坐标来自 [GeoNames cities15000.zip](https://download.geonames.org/export/dump/cities15000.zip) 的 2026-12-30 快照，原压缩包 SHA-256 为 4ACC42E5DCEB6354B4DCB726A6FFF6BD36FFDCDDF0397880F495346C6FD529A3。上游每日更新，当前下载内容可能不同。[数据说明及授权](https://download.geonames.org/export/dump/readme.txt) · [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)

以国家 CN、地物分类 P 和中文别名筛选，核对城市位置。保留 59 个原有设置槽位及中文显示名，记录上游 geonameId，纬度与经度取小数点后三位。配置目录包含快照，正常构建无需访问网络。编号同时用于天气缓存和偏好，更新时不得重排。坐标代表城市中心附近，不代表用户位置。

## 日历

由 tools/generate-lunar.mjs 使用 Node 24.22.3 的 Intl 与 ICU 78.3 生成北京时间 2025–2040 年的 5844 个农历日期。以香港天文台的 [2027 对照表](https://www.hko.gov.hk/en/gts/time/calendar/pdf/files/2027e.pdf) 和 [2030 对照表](https://www.hko.gov.hk/en/gts/time/calendar/pdf/files/2030e.pdf) 校正两个正月边界。构建不复制旧二进制表或第三方年历文件。

中国大陆共 14 段放假安排与 11 个调休工作日按[2026 年通知](https://www.beijing.gov.cn/cs/gncs/zcwj/202603/t20260327_4568275.html)及[2027 年通知](https://www.hubei.gov.cn/zfwj/ezbd/202611/t20261111_6083134.shtml)核对。范围外按周一至周五估算。维护者应在新公告发布后更新 calendar.h 和休息日测试。

## 来源边界

项目基于 V36.1。字体及天气服务见 THIRD_PARTY_NOTICES.md。手机测试中的局域网地址、配对码和便签均为合成测试数据。原创代码采用 MIT，第三方资源遵循各自许可。
