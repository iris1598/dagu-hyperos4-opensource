# Xiaomi Pad 5 Pro 12.4 (`dagu`) — HyperOS 4 (Android 17 / SDK 37) Port Source & Patches

本仓库开源了将 **Xiaomi Pad 6S Pro 12.4 (`sheng`) HyperOS 4.0.4.0 (`OS4.0.4.0.XNXCNXM`, Android 17 / SDK 37)** 完整移植至 **Xiaomi Pad 5 Pro 12.4 (`dagu`, SM8250 / `kona`, VNDK 30, Linux 4.19.325)** 所需的全部自研源码、内核补丁、设备配置、SELinux/VINTF 补丁与技术文档。

> **开源范围说明**：本仓库仅包含原创源码（C/Shell）、统一差异补丁（`.patch`/`.diff`）、配置文件（XML/RC/SEPolicy）及文档，不包含小米闭源系统二进制与专有资源。完整预编译产物与一键线刷包请参见对应 Release。

---

## 核心技术特性

| 模块 | 实现方案 |
| --- | --- |
| **目标硬件** | Xiaomi Pad 5 Pro 12.4 (`dagu`, `22081281AC`, SM8250 / `kona`, 1600×2560 120Hz LCD) |
| **移植底包 / 源包** | Base: `dagu` `OS2.0.10.0.ULZCNXM` (VNDK 30 / FCM 5) · Port: `sheng` `OS4.0.4.0.XNXCNXM` (Android 17 / SDK 37) |
| **29 个纯 C Bionic AIDL 桥接** | 在 `vendor`（VNDK 30）上以纯 C + `libbinder_ndk.so` + `libhidlbase.so` 零 glibc 依赖实现 29 个 AIDL HAL 桥接/原生服务（涵盖 Thermal V3、Power、Health、Boot、Memtrack、Dumpstate、DisplayFeature、DisplayConfig、MiHwcExtension、Dolby DMS、MiCharge、TouchFeature、KeyboardNanoApp、Perf2、UniPerf、MiSys、MiDevAuth、MtdService、TidaService、Mlipay、Mfidoca、Soter、SLA、QccVndHal、ServiceTracker、SensorsCalibrate、CitSensor、Blackbox、QtiAlarm），已通过全量反编译 ABI 审计 |
| **Linux 4.19.325 A17 内核** | 基于 `LineageOS/android_kernel_xiaomi_sm8250` (`lineage-24.0`, `e581642becc4`) 定制 44 个提交（`0001~0044`）：Android 17 BPF/netd/uprobestats/miuitcptracker 版本伪装与 5 个现代 syscall（`pidfd_getfd`/`faccessat2`/`process_madvise`/`process_mrelease`/`futex_waitv`）、HyperOS 4 MILLET (29+31) / `MI_BINDER_PRIO` / `BINDER_OPT` / `cma_balance` / `kshrink_slabd` / `ntsync` / `MI_RECLAIM` / `SF_BINDER`、Clang ThinLTO（`< 58 MiB`）+ ARM64 CNP / NEON LZ4 / 统一汇编内存库、Linux 6.1 Zstd + `ZRAM_MULTI_COMP`（`page-cluster=0`）、`SPECULATIVE_PAGE_FAULT` 无锁缺页、`RCU_BOOST`、`BLK_WBT=n`、`BBR+FQ` 及二代笔/显示/触摸越界等 7 项驱动修复；另提供 **KernelSU-Next** 非 KPROBES 手动 Hook 补丁 |
| **已验证主力功能** | SELinux `Enforcing`、人脸解锁、二代灵感触控笔（已对齐 `1600,2560,12.4` 分辨率参数）、磁吸键盘在线验签（已关闭 `support_keyboard_mute_light` 修复倾角误亮大写锁灯）、67W USB-PD 快充与拔电秒断充、硬件 HDR10 + Dolby Vision 播放、原生 Android 17 `ThermalHAL V3`、SM8250 专属 `MiuiBooster` 频点/DDR 表、修补版 `MiuiCamera`、11-bit `2047` 亮度曲线、双 Wi-Fi 加速、通讯共享、完整 MSLG PC 级应用引擎（WPS PC / CAJViewer PC / 中望 CAD PC） |

---

## 目录结构

```text
.
├── aidl_bridges/                 # 29 个纯 C Bionic AIDL 桥接完整源码、头文件、构建脚本与审计报告
│   ├── include/                  #   bionic_bridge.h, hidl_client.h
│   ├── src/                      #   29 个 bridge .c + crtbegin_android.c + hidl_client.c
│   ├── init/                     #   vendor/etc/init/*.rc 启动脚本
│   ├── vintf/                    #   vendor/etc/vintf/manifest/*.xml 声明
│   ├── build_bridge.sh           #   单个桥接编译 + ABI 门禁脚本
│   ├── build_all.sh              #   一键编译全部 29 个桥接
│   ├── AUDIT_REPORT.md           #   反编译全量核验报告（v33 全绿）
│   └── README.md
├── kernel/                       # Linux 4.19.325 Android 17 / HyperOS 4 内核补丁与配置
│   ├── patches/
│   │   ├── series/               #   0001~0044 逐提交 git format-patch
│   │   ├── dagu_4.19.325_a17_combined.patch
│   │   └── dagu_4.19.325_ksu_next_hooks.patch
│   ├── configs/                  #   标准版与 KernelSU-Next 版完整 .config
│   └── README.md
├── device_configs/               # 机型配置、Overlay XML、SELinux/VINTF/Prop 差异、相机补丁
│   ├── device_features/          #   product/etc/device_features/dagu.xml
│   ├── cust_features/            #   mi_ext/product/etc/cust_features/device_features.xml 及 diff（键盘/手写笔/蓝牙/AON/SAR 对齐）
│   ├── miuibooster/              #   product/etc/miuibooster/miuibooster_config.json 及 diff（SM8250 CPU/GPU/DDR 频点表）
│   ├── taiyi/                    #   mi_ext/product/ai/taiyi/config/ 禁用 SM8550 Hexagon v73 QNN 补丁
│   ├── displayconfig/            #   display_id_4630946924038420097.xml 等
│   ├── overlays/                 #   AospFrameworkResOverlay / MiuiFrameworkResOverlay / MiuiPowerInsightOverlay XML
│   ├── selinux/                  #   vendor_sepolicy / file_contexts / service_contexts / product_sepolicy diffs
│   ├── vintf/                    #   system_ext manifest / hyper_bpfloader.rc diffs
│   ├── build_prop_diffs/         #   各分区 build.prop 精确 diff
│   ├── camera_patch/             #   MiuiCamera CameraConstructCompat.smali (Android 17 21-arg StreamConfigurationMap)
│   └── dagu_os4_super_layout.json
└── docs/                         # 完整移植报告、可复现交接手册与 SM8250 主线 6.18 调研蓝图
    ├── PORT_REPORT.md
    ├── HANDOVER_REPORT.md
    └── MAINLINE_6_18_BLUEPRINT.md
```

---

## 快速构建指南

1. **编译 29 个 AIDL 桥接**：详见 [`aidl_bridges/README.md`](aidl_bridges/README.md)
2. **编译 4.19.325 内核（标准版 / KernelSU-Next）**：详见 [`kernel/README.md`](kernel/README.md)
3. **复现完整 7 分区打包**：详见 [`docs/HANDOVER_REPORT.md`](docs/HANDOVER_REPORT.md)

---

## 许可协议与致谢

- `aidl_bridges/`、`device_configs/`、`docs/`：采用 **Apache License 2.0**（见 `LICENSE`）
- `kernel/patches/`、`kernel/configs/`：遵循 Linux 内核 **GPL-2.0-only**
- 致谢：LineageOS SM8250 内核团队、Xiaomi Kernel OpenSource (`dagu-s-oss` / `shuntian-x-oss`)、KernelSU-Next 团队、Kaniruka（二代笔补丁参考）。

> **免责声明**：刷机与修改系统分区存在风险，请自行备份重要数据（尤其是 `persist`、基带与个人文件）。本仓库仅用于学习交流，不对任何设备损坏承担责任。
