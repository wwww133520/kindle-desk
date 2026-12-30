# V36 地区配置

## 1. 当前布局

```text
config/regions/cn/
  region.h       地区常量 + lunar.h
  lunar.h        构建时生成的农历表（见 PROVENANCE.md）
  calendar.h     旧节假日函数/表（见 PROVENANCE.md）
  cities.json    城市目录源数据（见 PROVENANCE.md）
  cities.h       自动生成
```

`region.h` 当前定义：

```c
#define KD_REGION_ID "cn"
#define KD_REGION_NAME "Mainland China"
#define KD_REGION_TZ_OFFSET_SECONDS 28800
#define KD_REGION_WEATHER_TZ_ENC "Asia%2FShanghai"
#define KD_REGION_DEFAULT_CITY 0
#include "lunar.h"
```

`KD_REGION_TZ_OFFSET_SECONDS` 用于专注跨日、纯钟、工作进度、健康日界与设备本地
日期/时间；`KD_REGION_DEFAULT_CITY` 用于无配置时默认城市及非法索引回退；
`KD_REGION_WEATHER_TZ_ENC` 用于天气请求的时区参数。

## 2. 新增一个地区

1. 复制 `config/regions/cn` 到 `config/regions/<id>`。
2. 替换 `region.h` 常量、地区数据 `cities.json`、农历/节假日数据文件；若新地区
   不需要某些表，必须在 `region.h` /代码中提供兼容契约，不要保留虚假默认。
3. 更新 `calendar.h` 与农历显示文案（若适用）。目前 `lunar.h`/`calendar.h` 是
   中国地区格式，其他地区通常需要对应适配代码；本版不保证只换数据即可适配。
4. 重新生成城市：

```powershell
$env:KD36_REGION = '<地区 id>'
node tools/generate-cities.mjs
```

5. 构建 ARM；脚本会把地区目录加入 Include 路径：

```powershell
node tools/build-arm.mjs
```

`tools/build.mjs` 的构建报告会记录 `region`，但当前测试桩和手机页默认仍按
`config/regions/cn` 读取；新增地区前需同步调整测试路径与手机页说明。

## 3. 不是完整国际化的部分

- 所有设备/手机界面文案仍为中文简体；日期、星期、农历、节假日标签和按钮语义
  依赖中国地区规则。
- 无法仅靠地区目录改变 X11/触摸/电源/网络适配；它们仍是 PW4 平台代码。
- 城市天气缓存以数字 id 映射，旧默认城市 0 仍兼容 `xuzhou.json` 文件名。
- 发布前必须为新增地区的时区规则、坐标/农历/节假日来源提供可核查许可证据。
