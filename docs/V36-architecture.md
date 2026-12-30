# V36 架构、拆分与可移植边界

## 1. 工程分层

设备是单编译单元的 C99 风格头文件工程，入口仍是 `clock.c`；V36 的目标是让
**源码、数据、构建和发布输入可分离/可复建**，不是重写为多进程 GUI 应用。

```text
src/platform/pw4/
  clock.c       X11 连接、触摸设备、定时、休眠/恢复与主循环
  touch.h       goodix-ts ioctl 接触状态
  status.h      电池/充电/Wi-Fi 信号硬件读取
  extra.h       天气 curl 子进程与 power.sh 看门狗
  service.h     局域网管理 HTTP、临时 iptables 放行与清理

src/core/
  render.h      页面绘制、点击路由、三钟面、设置/日历
  status_view.h 顶栏状态哨兵/显示及 header_controls()
  focus.h / pure.h / wellness.h / notes.h / items.h / ...
  weather35.h / place.h / migrate.h / api.h

config/regions/cn/
  region.h      时区、默认城市、天气 timezone 参数
  lunar.h       农历表（见 PROVENANCE.md）
  calendar.h    节假日/调休表（见 PROVENANCE.md）
  cities.json   59 城市目录（见 PROVENANCE.md）
  cities.h      由 cities.json 生成

src/web/phone.html       手机页源文件
src/generated/           自动生成、被 .gitignore 和源码白名单排除
```

`clock.c` 只从 `src/platform/pw4` 取平台实现；核心通过 `render.h` 统一消费。
PC 测试用 `tests/native` 的 X11/文件输出桩替换平台，不改核心的业务逻辑。

## 2. 地区配置接入

构建时 Include 路径选择地区目录：

```text
-I src/core -I src/platform/pw4 -I src/generated -I config/regions/cn
```

`region.h` 提供：

- `KD_REGION_TZ_OFFSET_SECONDS`
- `KD_REGION_WEATHER_TZ_ENC`
- `KD_REGION_DEFAULT_CITY`

核心中的北京时间计算已改读这些常量（`focus.h`、`pure.h`、`hours.h`、`render.h`、
平台入口 `clock.c`），天气 URL 与默认城市也不在核心重复写死。`lunar.h` 由 `region.h`
包含，`calendar.h` 由地区 Include 路径解析。

边界：`config/regions/cn/region.h` 目前固定为中国大陆参数，UI 文案和节假日函数
仍是中文/中国规则；这是一个地区数据适配点，不是完整插件 ABI。新增地区详见
`V36-region-config.md`。

## 3. 平台适配边界

放入 `src/platform/pw4` 的文件承担以下设备专属工作：

- X11 root/pixmap/GC 创建与事件解析；
- `/tmp/pw4-desk23.lock` 单实例锁；
- `/dev/input` 触摸、goodix ioctl；
- `/sys/class/power_supply`、`/proc/net/wireless`；
- `/usr/bin/curl` 天气子进程与 `power.sh` 看门狗（`extra.h`）；
- `service.h` 的 socket、`/dev/urandom` 与临时 `iptables` 规则。

电池/充电/Wi‑Fi 的硬件读取在平台 `status.h`，而状态哨兵与顶栏绘制在核心
`status_view.h`；核心 `render.h` 只包含 `status_view.h`，不再直接包含硬件读取头。

核心仍假定 1072×1448 的 PW4 X11 帧缓冲，并由测试桩提供 `win/gc`、`io`、`SEND`、
`link_switch` 等符号；因此本版不声明兼容其他 Kindle 型号或桌面平台运行。

## 4. 可移植源码的含义

可移植/可复建在本版中指：

1. 不含本机盘符、用户目录、私有 node_modules 路径或 Windows 字体路径；
2. 固定工具/字体版本，`tools/build.mjs` 从源码和地区数据重新生成所有内嵌头；
3. 测试桩在构建目录从本工程源码重建，不依赖旧 EXE/PDB；
4. ARM 编译与 ZIP 打包只从白名单文件出发，输出不依赖设备或私人目录。

它不意味着核心已抽象为可在任意 GUI/硬件上直接运行的通用应用。

## 5. 数据目录与锁

- 运行数据写入当前工作目录，也就是入口 `cd` 到的 `desk36/`。
- `kd_migrate_v36()` 在核心 `loadstate()` 前仅执行一次；源目录相对当前目录为
  `../desk35`（优先）或 `../desk342`。
- 只复制固定允许清单及 `weather_<城市索引>.json`；写入临时文件后 rename。
- V36 继续使用 `/tmp/pw4-desk23.lock`，因此不会与仍在使用同一锁的 V35/V34
  实例并行。
