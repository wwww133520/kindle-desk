# V36 ARM 候选 · 安装与回退说明

> **状态：候选包仅由离线构建脚本生成；新数据包尚未实机验收，V36.1 首页已确认居中。**
> 安装和回退应由授权人员在可信环境执行；本次开发没有接触任何设备目录。

## 1. 包内文件

ARM 候选 ZIP 只包含以下新增路径（解压到 `/mnt/us` 后生效）：

```text
/mnt/us/documents/kindle_desk36.sh                 0755
/mnt/us/documents/desk36/clock                     0755
/mnt/us/documents/desk36/power.sh                  0755
/mnt/us/documents/desk36/LICENSE.txt               0644
/mnt/us/documents/desk36/THIRD-PARTY-NOTICES.txt   0644
/mnt/us/documents/desk36/licenses/OFL-1.1.txt      0644
```

不会包含或覆盖 `desk35/`、`desk342/` 或旧入口、用户数据、缓存、日志。
校验值在 `build/V36-ARM.sha256`，可通过对应 `sha256sum` 命令核对。

## 2. 安装前提

1. 退出当前运行的任何 Desk 实例（长按屏上退出或采用现有安全方式）。
   V36 与 V35.1 共享 `/tmp/pw4-desk23.lock`，不会并行运行。
2. 保留 `/mnt/us/documents/desk35/`（用户已实测的 V35.1 数据/安装）不要删除。
3. 确认候选 ZIP 的 SHA-256 与清单一致，并在可信 Wi‑Fi/人员环境操作。

## 3. 首次启动与只读继承

1. 将候选 ZIP 解压到 Kindle 用户根 `/mnt/us`（保留目录结构；如传输丢失可执行
   位，在设备上确认脚本/clock 为可执行）。
2. 启动：

```sh
sh /mnt/us/documents/kindle_desk36.sh
```

3. 入口脚本 `cd /mnt/us/documents/desk36`，以 `--run` 以后台方式启动
   `./clock`，日志追加到 `/mnt/us/desk36.log`。
4. 首次 `loadstate()` 执行 `kd_migrate_v36()`：
   - 若存在同级 `../desk35`，只读复制其中允许清单里、在 `desk36` 尚不存在的文件；
   - 没有 `desk35` 时，兼容回退到 `../desk342`；
   - 白名单：`daily.dat`、`prefs`、`notes32.dat`、`desk31.dat`、`xuzhou.json`、
     `note0.bin`…`note4.bin`、`note.tmp`、`txn`、`place35.dat`、`focus35.dat`、
     `weather_1.json`…`weather_<目录数-1>.json`；
   - 不复制 `clock`、`power.sh`、入口脚本、日志、`.v35-initialized`、临时文件、
     未知文件名；
   - 每个文件先写 `migrate.copy`、fsync 后 rename；全部成功才写
     `.v36-initialized` marker。源目录不写入、不改名。
5. 若 `desk36` 已有同名文件，则以 V36 自己的文件为准；不会覆盖。
6. 完成后，V36 期内的便签、排序、健康、计划、城市/纯钟、专注与天气缓存只写入
   `desk36/`。回退 V35.1 不会自动看到这些新修改。

## 4. 建议的 PW4 真机验收

- [ ] `kindle_desk36.sh` 独立启动，日志是 `/mnt/us/desk36.log`，旧 V35.1 仍在。
- [ ] 首次启动后 `.v36-initialized` 出现；`desk35/` 文件哈希/时间不变。
- [ ] 旧便签顺序/完成/提醒/健康/计划/城市/纯钟/专注统计在 `desk36` 一致；
      不应继承 `desk35/clock` 或日志。
- [ ] 三种钟面与常规页面：Noto 字形无中文缺字，数字/日期/按钮文字不溢出；
      三钟面普通分钟只做局部刷新，30 分钟/跨日全刷，无明显新增鬼影。
- [ ] 手机管理页：页面与 10 分钟过期/手动关闭/QR 正常；页面底部 Open-Meteo
      署名可见；城市缓存切换仍隔离。
- [ ] 右上角长按 3 秒退出；重新启动 V35.1 入口可回退；共享锁无并行。
- [ ] 电池、充电、Wi‑Fi、休眠恢复、真实 iptables、实体扫码与断网等既有真机项。

V36 测试桩的屏幕/HTTP/迁移结果不能代替以上真机证据。

## 5. 回退步骤

1. 在 `desk36` 右上角“退出”长按 3 秒并等待进程结束；不要直接断电。
2. 启动保留的 V35.1 入口：

```sh
sh /mnt/us/documents/kindle_desk35.sh
```

3. 确认 V35.1 的便签、健康、计划、城市/纯钟、专注统计仍是升级前状态。
4. V36 期间产生的新数据仅在 `desk36/`，不会反向同步；需要保留时另做可信备份。
5. 确认不再需要 V36 后，可在设备上仅删除 V36 的新增路径。不要删除任何旧版本
   目录，也不要直接覆盖 `desk35/` 或 `desk342/`。

## 6. 安全边界

- 管理页只应在可信局域网使用，连接为 HTTP 未加密，配对码是凭证。
- 候选源码中的配对码/地址/便签均为合成测试夹具，不是设备真实值。
- 未获得独立发布审计和真实 PW4 验收前，不将此候选宣称为正式发布版。
