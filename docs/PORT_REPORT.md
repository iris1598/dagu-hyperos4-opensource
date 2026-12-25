# 小米平板 5 Pro 12.4 (`dagu`) 移植澎湃 OS 4.0.4.0 (Android 17) 技术总结报告

> [!NOTE]
> **当前版本**：`v9`（内核 `v13` + 完整 29 进程 / 31 接口 AIDL 桥接 + SELinux Enforcing 深度打磨版）  
> **生成时间**：2026-12-21  
> **实机状态**：已在 `dagu`（`22081281AC` / SM8250）实机稳定运行 **Android 17 (SDK 37) · HyperOS `OS4.0.4.0.XNXCNXM`**，SELinux 全程 **Enforcing**，核心硬件与外设均已实测通过。

---

## 1. 项目总览与整体架构

本项目以小米平板 5 Pro 12.4 (`dagu`，SM8250 / `kona`，原厂 VNDK 30 / FCM 5) 为目标设备，将自研升级的 **Linux 4.19.325** 内核、**全套 HIDL→AIDL 原生 C/Bionic 桥接层**，以及 **小米平板 6S Pro 12.4 (`sheng`) 官方澎湃 OS 4.0.4.0 (`OS4.0.4.0.XNXCNXM`, Android 17)** 系统分区整合为一套可直接 `fastboot` 线刷的完整镜像。

```mermaid
flowchart TD
    A["HyperOS 4.0.4.0 Framework & Apps (Android 17 / SDK 37 / platform_app_36)"] --> B["Android 17 ServiceManager & SELinux (30.0.cil 映射增强)"]
    B --> C["29 个原生 Bionic AIDL 桥接守护进程 (31 个 AIDL 接口, 0 glibc 依赖)"]
    B --> D["原生保留的 HIDL / 系统 HAL (Camera / Audio / DRM 1.3 / Sensors / Wi-Fi / BT)"]
    C --> E["dagu 原厂 VNDK 30 HIDL HAL + 直接 sysfs / netlink 驱动接口"]
    D --> F["自编译 Linux 4.19.325-cip137-st21-perf-dagu-a17+ 内核 (boot.img v13)"]
    E --> F
```

| 维度 | 改造前（原厂 `dagu` OS2） | 改造后（当前 `v9`） |
| :--- | :--- | :--- |
| 安卓 / 系统版本 | Android 13 / HyperOS 2.0 | **Android 17 (SDK 37) / HyperOS 4.0.4.0 (`sheng`)** |
| 内核版本 | 早期开源 4.19 | **Linux `4.19.325-cip137-st21-perf-dagu-a17+`**（`Image` 47.1 MiB < 64 MiB ABL 限制） |
| 底层接口形态 | 纯旧版 HIDL (VNDK 30) | **29 个自编译 AIDL 桥接进程 / 31 个 AIDL 接口** + 完整原厂 HIDL 后端 |
| 安全策略 | SELinux Enforcing (API 30) | **SELinux Enforcing (API 37 + `30.0.cil` 映射补齐)**，`secilc` 0 报错 |
| 实机运行指标 | — | 0 重启循环服务 · 0 `hw-Parcel` 错误 · AVC 较 v8 降 70%（`2834 → 854`） |

---

## 2. 第一部分：Linux 4.19.325 内核升级与特性回移

内核源码位于 WSL2 `/home/miku1598/kernel_work/kernel_xiaomi_sm8250`（分支 `dagu-a17-hyperos`，HEAD `2500e53e2b`），基于上游 `lineage-24.0` 的 `4.19.325-cip137` 基线叠加 **13 笔定制提交**：

| 提交 | 改造内容 | 解决的核心问题 |
| :--- | :--- | :--- |
| `e87bbefd52` | Android 17 BPF `uname` 伪装、HyperOS 基础内核配置与 Clang 19 编译适配 | 打通高版本 Clang 编译与 Android 17 `bpfloader` 内核版本门槛 |
| `04e018a485` | 移植 Himax HX83121A 二代手写笔寄存器配置修复（`himax_set_pen_type_func`，寄存器 `0x10007414` 写入 `0xA88AA88A` + 30ms 回读校验 + 唤醒重载 + 互斥锁） | 彻底修复第三方/开源内核二代手写笔断触、快速点按漏笔问题 |
| `bd860db461` | 移植官方 `MI_RECLAIM`、`SF_BINDER`、`NEW_PEN_CONNECT_STRATEGY` 及原厂 RNDIS/RSEQ 配置 | 恢复小米内存回收、SurfaceFlinger Binder 优先级与新手写笔连接策略 |
| `4a38ace143` | 从小米最新开源新机内核 `Xiaomi_Kernel_OpenSource-shuntian-x-oss` 回移 `kshrink_slabd`、`ntsync` 与官方 Android 17 `MILLET` 冻结框架 | 赋予旧内核新机异步 slab 回收、Wine/Proton `ntsync` 与新版墓碑机制 |
| `5d96a29a3c` | 关闭 LTO/CFI/SCS（保持 `Image` < 64 MiB）并加固早期 `millet_sendto_user` 空指针保护 | 解决小米 ABL 引导加载器 >64 MiB 拒绝启动及开机早期崩溃 |
| `ce1130bfd7` | 限定 BPF 伪装仅作用于 `bpfloader`/`netbpfload`、关闭 `FUSE_BPF`、修复 `binder_wait_for_work` 钩子与 `cgroup_disable=pressure` | 解决开机动画崩重启与 PSI cgroup 兼容问题 |
| `27ebda0d08` | 修复 `mi_binder_wait_for_work` 在 `binder_inner_proc_lock` 下的空指针竞态 | 消除高并发 Binder 唤醒时的内核 Panic |
| `7901c43798` | `qcacld-3.0` 优先加载 `wlan/qca_cld/qca6390/WCNSS_qcom_cfg.ini` | 完美兼容原厂 HyperOS vendor 的 Wi-Fi 配置文件路径 |
| `9772ce74f1` | 恢复小米 HyperOS 显示/背光 sysfs 节点（`brightness_clone`、`disp_param`、`wp_info`）并修复 `dualktz8866` 背光注册 | 解决亮屏无背光/黑屏与色彩显示节点缺失 |
| `1124178a72` | 同时支持 MILLET Netlink `29`（HyperOS 2）与 `31`（Android 17）及 `qca6390` `wlan_mac.bin` 回退 | 跨系统版本兼容墓碑冻结通信与原厂 Wi-Fi MAC |
| `0f4b9a904e` | 与官方 `OS2.0.10.0` 稳妥实用档完整对齐（`PERF_CRITICAL_RT_TASK`、`BOOT_INFO`、`HWCONF_MANAGER`、`XLOGCHAR`、`THERMAL_DIMMING`、`HIMAX_INSPECT`、`FORTIFY_SOURCE`、`KPTI`） | 对齐原厂硬件信息、触控诊断、温控背光与安全加固 |
| `2925c5f11a` | 为 HyperOS 4 `miuitcptracker` BPF helper 补上内核版本伪装 | 解决 HyperOS 4 网络追踪 BPF 加载失败 |
| `2500e53e2b` | `kernel/sys.c` 为 `netd` 与 `uprobestatsbpfloader` 伪装 `5.10.239-perf` | 解决 Android 17 `libnetd_updatable.so` 强制要求内核 ≥ 5.4.0 导致的 `netd` 崩溃卡开机动画 |

---

## 3. 第二部分：HIDL → AIDL 底层桥接体系（29 进程 / 31 接口）

全部桥接均以纯 C + Android NDK `libbinder_ndk` / `libhidlbase` 在 `bridge_sdk/` 编译为 **零 glibc 依赖** 的 AArch64 Bionic PIE 二进制，配合独立 init RC（`dagu_aidl_bridges.rc` + `android.hardware.thermal-service.bridge.rc`）与 VINTF Manifest 注入 `vendor_a`。

### 3.1 完整桥接清单

| 分类 | 桥接服务进程（`/vendor/bin/hw/...`） | 对外暴露的 AIDL 接口 | 底层对接方式 |
| :--- | :--- | :--- | :--- |
| **AOSP 核心 HAL (6)** | `android.hardware.health-service.bridge` | `android.hardware.health.IHealth/default` (V3) | **Netlink `KOBJECT_UEVENT` 实时监听** + `power_supply` sysfs（含 `usb/real_type` AC/USB 识别） |
| | `android.hardware.thermal-service.bridge` | `android.hardware.thermal.IThermal/default` (V3) | **v9 新增**：动态发现 27 路 `/sys/class/thermal/thermal_zone*` 与冷却设备，实时上报温度/阈值与回调 |
| | `android.hardware.power-service.bridge` | `android.hardware.power.IPower/default` | 桥接 `power@1.2` + `perf` 提示 |
| | `android.hardware.boot-service.bridge` | `android.hardware.boot.IBootControl/default` | 桥接 `boot@1.0`/`1.1` GPT A/B 槽位控制 |
| | `android.hardware.memtrack-service.bridge` | `android.hardware.memtrack.IMemtrack/default` | 桥接 `memtrack@1.0` + KGSL/ION 统计 |
| | `android.hardware.dumpstate-service.bridge` | `android.hardware.dumpstate.IDumpstateDevice/default` | 桥接 `dumpstate@1.1` |
| **小米专属 HAL (14)** | `vendor.xiaomi.hardware.micharge-service.bridge` | `vendor.xiaomi.hardware.micharge.IMiCharge/default` | 双向桥接 `micharge@1.0`（支持 67W `USB_PD` 快充握手与电池遥测） |
| | `vendor.xiaomi.hw.touchfeature-service.bridge` | `vendor.xiaomi.hw.touchfeature.ITouchFeature/default` | 双向桥接 `touchfeature@1.0`（`system_server` + 蓝牙二代笔模式同步） |
| | `vendor.xiaomi.hardware.keyboardnanoapp_aidl-service.bridge` | `...keyboardnanoapp_aidl.IKeyboardNanoapp_aidl/default` | 双向回调桥接 `keyboardnanoapp@1.0`（磁吸键盘 MCU 通信） |
| | `vendor.xiaomi.hardware.aidl.midevauth-service.bridge` | `...aidl.midevauth.IMidevauthService/default` | 桥接 `midevauth@1.0`（磁吸键盘在线密钥挑战认证） |
| | `vendor.xiaomi.hardware.aidl.mtdservice-service.bridge` | `...aidl.mtdservice.IMTService/default` | 桥接 `mtdservice@1.0..1.3`（查找设备 `fdsd`、FID、IFAA/FIDO/Soter/Widevine 密钥管理） |
| | `vendor.xiaomi.hardware.displayfeature_aidl-service.bridge` | `...displayfeature_aidl.IDisplayFeature/default` | 双向回调桥接 `displayfeature@1.0` |
| | `vendor.xiaomi.hardware.display.mihwcextension-service.bridge` | `...display.mihwcextension.IMiHwcExtension/default` | 桥接小米 HWC 扩展接口 |
| | `vendor.xiaomi.hardware.misys-service.bridge` | `IMiSysCore/default`、`IMiSysImpl/default`、`IMiSysVfs/default` | 桥接 `misys@1.0..4.0` + 修正 `IReadResult`/`IBufferReadResult` 偏移 `+8` |
| | `vendor.xiaomi.hardware.mlipay-service.bridge` | `vendor.xiaomi.hardware.mlipay.IMlipayService/default` | 桥接 `mlipay@1.1` |
| | `vendor.xiaomi.hardware.mfidoca-service.bridge` | `vendor.xiaomi.hardware.mfidoca.IFidoService/default` | 桥接 `mfidoca@1.0` |
| | `vendor.xiaomi.hardware.aidl.tidaservice-service.bridge` | `...aidl.tidaservice.ITidaService/default` | 桥接 `tidaservice@1.2` |
| | `vendor.xiaomi.hardware.uniperf-service.bridge` | `vendor.xiaomi.hardware.uniperf.IUniperf/default` | 桥接小米性能调度接口 |
| | `vendor.xiaomi.sensor.citsensorservice-service.bridge` | `...citsensorservice.ICitSensorService/default` | 桥接 `citsensorservice@1.1` |
| | `vendor.xiaomi.hardware.blackbox-service.bridge` | `vendor.xiaomi.hardware.blackbox.IBlackboxImpl/default` | 兼容实现小米黑匣子日志接口 |
| **高通 & 杜比 HAL (9)** | `vendor.dolby.dms-service.bridge` | `vendor.dolby.dms.IDms/default` | 双向回调桥接 `vendor.dolby.hardware.dms@2.0`（杜比全景声） |
| | `vendor.qti.hardware.display.config-service.bridge` | `...display.config.IDisplayConfig/default` | 桥接 `display.config@2.0`（120Hz/60Hz、Display-P3、HDR10/HLG） |
| | `vendor.qti.hardware.perf2-service.bridge` | `vendor.qti.hardware.perf2.IPerf/default` | 桥接 `perf@2.2`（高通 Perf Boost） |
| | `vendor.qti.hardware.alarm-service.bridge` | `vendor.qti.hardware.alarm.IAlarm/default` | 桥接 `alarm@1.0` |
| | `vendor.qti.hardware.sensorscalibrate-service.bridge` | `...sensorscalibrate.ISensorsCalibrate/default` | 桥接 `sensorscalibrate@1.0` |
| | `vendor.qti.hardware.servicetrackeraidl-service.bridge` | `...servicetrackeraidl.IServicetracker/default` | 桥接 `servicetracker@1.2` |
| | `vendor.qti.hardware.soter-service.bridge` | `vendor.qti.hardware.soter.ISoter/default` | 桥接 `soter@1.0` |
| | `vendor.qti.qccvndhal_aidl-service.bridge` | `vendor.qti.qccvndhal_aidl.IQccvndhal/qccvndhal` | 桥接 `qccvndhal@1.0` |
| | `vendor.qti.sla.service-service.bridge` | `vendor.qti.sla.service.ISlaAIDLService/default` | 桥接高通 SLA 网络加速接口 |

### 3.2 桥接框架层 5 项核心根因修复
1. **HIDL Scatter-Gather 栈生命周期修复（`hidl_client.c` / `hidl_client.h`）**：新增 `hidl_parcel_t` 内联 `hdrs[24]` 与 `owned_bufs[24]` 缓冲池，彻底解决此前连续 `hidl_parcel_write_string` 覆写栈上 `hidl_vec_hdr_t` 导致 `hwservicemanager` 报错 `Buffer length 47 does not match expected size 8` 的全局故障（一次性修复手写笔书写、67W 快充、磁吸键盘与查找设备底层通信）。
2. **NDK 反向回调类关联修复（`bionic_bridge.h` `bridge_cb_associate()`）**：为 `health`、`displayfeature`、`misys`、`keyboardnanoapp`、`dolby_dms`、`thermal` 全部 6 个带回调的桥接补上 `AIBinder_associateClass()`，解决 Android 17 `AIBinder_prepareTransaction` 拒绝无类关联的远端回调导致的 `BatteryService` 空指针。
3. **非空数组序列化防 NPE 加固（`bionic_bridge.h`）**：引入 `aidl_write_bytes_nonnull` / `aidl_write_i32s_nonnull` / `aidl_write_i64s_nonnull`，替换全部 11 个桥接中的 `AParcel_write*Array(out, NULL, 0)`，防止空结果被编码为 Java `null` 触发系统服务空指针崩溃。
4. **`misys` 结构体偏移修正（`misys_aidl_bridge.c`）**：反汇编 `misys@1.0.so` / `misys@2.0.so` 确认 `IReadResult` 与 `IBufferReadResult` 均在 `+0` 放 `int32_t value`、`+8` 放 `hidl_string`/`hidl_vec`，修正读取偏移与 `parent_offset = 8`，彻底消除 `hw-Parcel` 报错。
5. **电池热插拔即时响应（`health_aidl_service.c`）**：从 15 秒轮询升级为内核 `NETLINK_KOBJECT_UEVENT`（`SUBSYSTEM=power_supply`）监听 + 50ms 事件合并 + `usb/real_type` 判断，拔掉充电线毫秒级断开充电图标。

---

## 4. 第三部分：系统分区适配、SELinux 与启动修复

### 4.1 关键分区与启动适配
- **`vendor_a`（保留 `dagu` 原厂固件/驱动 + 注入 AIDL 桥接）**：
  - 将 `/vendor/ueventd.rc` 迁移至 `/vendor/etc/ueventd.rc`（Android 17 `ueventd` 已移除根目录读取）。
  - `vendor_file_contexts` 补回 `/dev/ion u:object_r:ion_device:s0`（Android 17 `plat_file_contexts` 移除 `/dev/ion`，此前导致 `keymaster-4-0` 与 `sscrpcd` 启动失败）。
  - 统一使用 `mkfs.erofs` (`lz4hc,9`) 打包并通过 `fsck.erofs` 校验，合入动态分区 `super.img`（总计 7.10 GB / 9.12 GB）。
- **`system_a`（`sheng` OS4.0.4.0 原包最小化精准补丁）**：
  - 修复 `system/etc/selinux/mapping/30.0.cil`：Android 17 官方停止维护 API 30 映射，导致 `platform_app_30_0` / `priv_app_30_0` / `untrusted_app_30_0` 缺失新版本域；补齐 `platform_app_36`、`priv_app_36`、`untrusted_app_34` 映射后，所有 Android 17 系统应用（`com.xiaomi.devauth`、`com.xiaomi.finddevice`、`com.miui.home` 等）自动继承全部 vendor 策略。
  - 清理临时调试脚本（`dagu_early_log.rc` 与 `plat_sepolicy.cil` 临时规则）。
- **`vendor_boot` & `vbmeta`**：保持与 `dagu` 硬件匹配的 `vendor_boot.img`（`1.6M`）和关闭 AVB 校验的 `vbmeta.img` / `vbmeta_system.img`。

### 4.2 SELinux 演进（`vendor_sepolicy.cil` V1 ~ V6，`secilc -c 30` 全程 0 报错）
- **V1 / V2**：建立 `dagu_aidl_bridge` 域与 `dagu_aidl_bridge_service` 标签；补全 A17 下 `surfaceflinger`、`bootanim`、`zygote`、`cameraserver`、`audioserver`、`hal_bootctl_default`、`vendor_qti_init_shell` 对旧 vendor 属性/设备的访问权限。
- **V3 / V4**：补齐蓝牙手写笔连接 `ITouchFeature`、`hal_health_default` 监听 `netlink_kobject_uevent_socket` 与读写 `vendor_sysfs_battery_supply`、`system_server` 电池节点及传感器 `diag` 权限。
- **V5**：补齐 `bluetooth` 读 `vendor_touchfeature_prop` 与 `netlink_kobject_uevent_socket setopt`、`dagu_aidl_bridge` 访问 `/mnt/vendor` 与 Dolby `setsched`、`system_server` 访问 `hal_midevauth_hwservice`，以及 `vendor_service_contexts` 补全 `IQccvndhal/qccvndhal`。
- **V6（v9 深度打磨）**：
  - 完整放通 `hal_thermal_default` 的 AIDL V3 服务注册、Binder 回调与 `sysfs_thermal`/`battery` 读取权限。
  - 新增专用标签 `vendor_qspmhal_aidl_service` + `dontaudit`：在不阻塞 `waitForService` 的前提下彻底静默 458 次 `IQspmhal` 刷屏，毫秒级回退走原生 HIDL `qspmhal@1.0`。
  - 放通 `vendor_hal_perf_default` 访问 `system_server /proc`（恢复高通应用启动加速）、`MiuiWifiService` 读 `wifi_hal_prop`、`com.miui.home` 读 `vendor_display_prop`/`vendor_frc_prop`、`misight` 锁 `event.db`、`mediaswcodec`、`vendor_cnd` 与 `bootanim`。
  - 通过 `dontaudit appdomain vendor_dpmtcm_socket_30_0` 静默 1000+ 次无用 `TcmReceiver` 刷屏。
  - 为实机采集到的全部 **29 个** 未贴标签 `/sys/devices/platform/soc/.../wakeup` 节点补全 `genfscon sysfs_wakeup`。

---

## 5. 第四部分：关键排障与实机验证记录

| 阶段 | 遇到的现象 | 定位的根因 | 验证结果 |
| :--- | :--- | :--- | :--- |
| 首次刷机卡 Logo / 进 Fastboot | 开机卡品牌 Logo 或直接回 Fastboot | A/B `slot-unbootable` + `/vendor/ueventd.rc` 路径变更 + `/dev/ion` 丢失标签 | 成功越过 `init`、`keymaster` 与 `sscrpcd` |
| 卡开机动画 | 开机动画转圈后停滞 | Android 17 `libnetd_updatable.so` 拒绝 <5.4.0 内核导致 `netd` 崩循环 | `boot.img` v13 伪装 `5.10.239-perf` 后顺利启动 `system_server` |
| `system_server` 崩重启（v5） | 进桌面之前 `JobSchedulerService` 空指针 | `health_aidl_service` 回调缺少 `AIBinder_associateClass` 导致 `HealthInfo == null` | 补齐 6 个回调桥接关联后**首次成功亮屏进 OS4 桌面** |
| 手写笔/快充/拔线三问题（v6→v7） | 笔不能写、不激活 67W、拔线不断充 | `hidl_client.c` 栈上 `hidl_vec_hdr_t` 覆写导致所有 HIDL 转发失效 + `health` 15s 轮询 | 修复后 `IMiCharge`、`ITouchFeature`、`KeyboardNanoApp` 全部返回真实硬件数据 |
| 磁吸键盘触发软重启（v7→v8） | 进锁屏/查找设备后每 15s 软重启 | `30.0.cil` 缺 `platform_app_36` 映射 → `com.xiaomi.devauth` 被拒 → `KeyboardAuthHelper.java:270` NPE | 补齐 `30.0.cil` 后**磁吸键盘在线认证 PASS**，手写笔、67W 快充、拔线秒断、查找设备激活**全部正常** |
| B站 HDR 视频实测（v8） | 实机播放 B站 HDR10 视频 | — | `SurfaceFlinger` 实测：`composition=DEVICE(2)` 纯 HWC 硬合、`BT2020_ITU_PQ`、`hdr metadata=3`、`ColorMode::DISPLAY_P3`、`60Hz` 自适应、`OMX.qcom.video.decoder.hevc` 硬件 10-bit 解码全绿 |
| 细节打磨与复查（v9） | `ThermalHAL 2.0` 温度读数为空 + 2834 条 AVC | 缺少 AIDL V3 温控服务 + 高频 `IQspmhal`/`TcmReceiver`/wakeup SELinux 拦截 | `ThermalHAL AIDL 3` 在线并实时读出 **27 路温区**；AVC 从 **2834 降至 854（-70%）**，0 桥接错误，0 重启服务 |

---

## 6. 第五部分：最终产物清单与刷机指南

### 6.1 最终发布目录（[dagu_os4_sheng_release](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release)）

| 文件 | 大小 | 说明 / 校验 |
| :--- | :--- | :--- |
| [super.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release/super.img) | `6.7G` | Sparse 动态分区镜像（含 `v9` `vendor_a` + `v8` `system_a` + `system_ext_a` + `product_a` + `odm_a` + `mi_ext_a` + `mi_product_a`），SHA-256: `489ded9e621074ae81b996439a3a913777b80ee44be2e7c438c997f61876763d` |
| [boot.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release/boot.img) | `65M` | 自编译 Linux `4.19.325` 内核 v13（commit `2500e53e2b`） |
| [vendor_boot.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release/vendor_boot.img) | `1.6M` | 适配 `dagu` 的 `vendor_boot` |
| [dtbo.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release/dtbo.img) | `32M` | `dagu` 设备树叠加镜像 |
| [vbmeta.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release/vbmeta.img) | `8.0K` | 已关闭 AVB 校验 |
| [vbmeta_system.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release/vbmeta_system.img) | `4.0K` | 已关闭 system AVB 校验 |
| [twrp_debug.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release/twrp_debug.img) | `192M` | 备用调试 Recovery |

另存底包目录 [dagu_os4_bottom_layer](file:///c:/Users/84637/Desktop/移植/dagu_os4_bottom_layer) 同步保留了单独的 [vendor_dagu_os4_aidl.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_bottom_layer/vendor_dagu_os4_aidl.img)（`799M`）与 [boot_dagu_v13_os2.img](file:///c:/Users/84637/Desktop/移植/dagu_os4_bottom_layer/boot_dagu_v13_os2.img)（`65M`）。

### 6.2 刷机命令备忘
- **仅更新系统/底层（保留数据）**：
  ```powershell
  cd "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release"
  fastboot flash boot_a boot.img
  fastboot flash super super.img
  fastboot set_active a
  fastboot reboot
  ```
- **全新完整刷入（首次从原厂系统迁移，需清数据）**：
  ```powershell
  cd "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release"
  fastboot --disable-verity --disable-verification flash vbmeta_a vbmeta.img
  fastboot --disable-verity --disable-verification flash vbmeta_system_a vbmeta_system.img
  fastboot flash boot_a boot.img
  fastboot flash vendor_boot_a vendor_boot.img
  fastboot flash dtbo_a dtbo.img
  fastboot flash super super.img
  fastboot set_active a
  fastboot -w
  fastboot reboot
  ```

---

## 7. 已知非阻塞差异与后续观察项
1. **`com.miui.powerkeeper` 后台线程 1 次 `IPowerModule` 异常**：`dagu` 硬件无该新平台 HIDL 模块，仅后台线程首次探测时抛 1 次 `NoSuchElementException`，不影响电量管理主功能。
2. **少数平台专属配置缺失**：如 `/odm/etc/touch/stylus_game_config.json`（系统自动回退内置默认配置）与 `/sys/class/thermal/thermal_message/charger_temp`（`dagu` 内核无此节点，无副作用）。
3. **待日常深度体验项**：长时间息屏待机功耗、澎湃互联/跨屏协同、外接 Type-C 扩展坞与 DP 视频输出、大型 3D 游戏高帧温控表现——后续如遇具体现象可继续基于 `v9` 迭代优化。
