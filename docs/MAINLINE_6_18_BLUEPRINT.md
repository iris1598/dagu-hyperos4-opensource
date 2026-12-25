# 小米平板 5 Pro 12.4 (`dagu`) Linux 6.18 主线内核 + 澎湃 OS 4 零分区侵入适配调研与工程蓝图（独立隔离实验线）

> [!CAUTION]
> **严格隔离声明（致接手本任务的独立窗口 / 开发者，必读！）**
> 本报告为**完全独立的实验性研究路线**，与当前已交付稳定主力版 **v14（Linux 4.19.325 + 29 AIDL 桥接）** 彻底隔离。**执行本蓝图时严禁读取、修改、覆盖或重打包以下任何主力生产目录与文件：**
> - ❌ **禁止改动**：`c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\`（v14 正式发布镜像）
> - ❌ **禁止改动**：`c:\Users\84637\Desktop\移植\dagu_os4_bottom_layer\`（v14 底层镜像）
> - ❌ **禁止改动**：`/home/miku1598/romforge_projects/dagu_os4_sheng/`（v14 正式 RomForge 工程与 `super_stage`）
> - ❌ **禁止改动**：`/home/miku1598/kernel_work/kernel_xiaomi_sm8250`（4.19.325 正式内核源码树，仅允许只读查阅 DTS 硬件参数）
> - ❌ **禁止刷写永久分区**：实验前期**严禁**执行 `fastboot flash boot` 或 `fastboot flash super`，仅允许通过 `fastboot boot <实验boot.img>` 临时引导，确保重启即可 100% 无损回到 v14 主力系统。
> - ✅ **专用隔离工作区（新建使用）**：
>   - WSL2 内核与 HAL 工程：`/home/miku1598/mainline_6_18_dagu/{linux-6.18,hal_workspace,ramdisk_overlay,out}/`
>   - Windows 交付/记录目录：`c:\Users\84637\Desktop\移植\dagu_mainline_6_18_research\`

---

## 1. 背景与参考标杆项目

- **参考开源标杆**：[Lw5959/xiaomi-elish-linux-6.18](https://github.com/Lw5959/xiaomi-elish-linux-6.18)（*小米平板 5 Pro 11" `elish` / SM8250 Linux 6.18.32 主线内核与澎湃 OS 4 Android 17 零分区侵入用户态 HAL 适配工程*）
- **核心架构范式**：
  1. **主线内核替代高通 4.19 BSP**：采用 Linux `6.18.x` 主线树 + `sm8250-mainline` 设备树框架，彻底摆脱 4.19 内核的 BPF/EROFS/cgroup/scheduler 回移泥潭。
  2. **全开源图形栈替代高通闭源图形库**：主线 `drm/msm`（DPU1）驱动面板 + **Mesa Turnip（Adreno 650 Vulkan 1.3）+ Zink/GLES** 替代闭源 `kgsl`/`libEGL_adreno.so`/`hwcomposer.kona.so`。
  3. **零分区侵入用户态 HAL（Early Bind Mount / OverlayFS）**：不破坏现有 `super.img` 动态分区，在 `init` 早期通过 ramdisk 叠加挂载自研 **Android 17 AIDL 图形与硬件 HAL 垫片**（`IComposer3`、`AIMapper`、`IAllocator` 等）以及 Mesa 库，直接把原厂/移植版澎湃 OS 4 上层系统拉到主线内核上运行。

---

## 2. `dagu`（板型 `L81A`）实机硬件总线清单与主线支持矩阵

以下硬件参数均从 `dagu` 实机内核设备树（`dagu-sm8250.dtsi`、`dagu-audio-overlay.dtsi`、`dsi-panel-l81a-42-04-0a-video.dtsi`）逐一核验，**直接标出与 `elish`（`K81A`）的关键差异**：

| 子系统 | `dagu`（12.4" `L81A`）实机芯片与总线地址 | 与 `elish`（11" `K81A`）差异 | Linux 6.18 主线现状 | 适配难度 |
| --- | --- | --- | --- | --- |
| **SoC / PMIC / UFS** | SM8250-AC (`kona`) + PM8150 / PM8150B / PM8150L | 基本一致 | **主线原生完善** | ★☆☆☆☆ |
| **GPU** | Adreno 650 | 一致 | **主线 `drm/msm` + Mesa Turnip（Vulkan 1.3）原生完善** | ★★☆☆☆ |
| **显示面板** | **Dual-DSI D-PHY Video Mode + DSC 1.1**（`xiaomi 42 04 0a`，单链 `800×2560`，双链合 `1600×2560`，DSC 8bpc/8bpp slice `800×20`，60/120Hz；ENP=`TLMM 130`，ENN=`TLMM 131`） | **不同面板**（`dagu` 为 12.4 寸华星/天马 Dual-DSI + DSC 1.1 视频模式） | `drm/msm` 6.18 支持 Dual-DSI + DSC 1.1，需新建 `panel-xiaomi-dagu-l81a.c` 驱动并移植 init seq | ★★★☆☆ |
| **背光芯片** | **双 `ktz8866`**：`ktz8866a`（`qupv3_se11_i2c@0x11`，`hwen=TLMM 139`）+ `ktz8866b`（`qupv3_se9_i2c@0x11`） | 双路背光同步 | **主线已有 `drivers/video/backlight/ktz8866.c`**，需做双实例亮度同步联动 | ★★☆☆☆ |
| **触控 + 二代笔** | **Himax `HX83121A`**（`qupv3_se4_spi@0`，`irq=TLMM 39`，`rst=TLMM 100`，`1600×2560`，二代笔模式寄存器 `0x10007414 = 0xA88AA88A`） | **完全不同**（`elish` 用 Novatek `nt36523`，`dagu` 用 Himax SPI） | **主线无内置驱动**；需将 `hx83121a` SPI 驱动（含二代笔补丁）移植到 6.18 | ★★★★☆ |
| **Wi-Fi / 蓝牙** | Qualcomm `QCA6390` (`hastings`) | 一致 | **主线 `ath11k_pci` + `hci_qca` 成熟**（需配套 `firmware_mnt` 固件） | ★★☆☆☆ |
| **四扬声器音频** | **4× Cirrus `cs35l41`**（`qupv3_se3_i2c@0x41,0x43` + `qupv3_se1_i2c@0x40,0x42`）+ `wcd938x` | 比 `elish` 八扬声器更规整 | **主线已有 `cs35l41` + `wcd938x` + `q6apm`/`q6asm`**，需编写拓扑与 Android Audio HAL (ALSA/TinyALSA) | ★★★☆☆ |
| **USB 3.2 + DP 输出** | `usb0` + `usb_qmp_dp_phy` + **Parade `ps5169`**（`qupv3_se17_i2c@0x28`） | `dagu` 独有 USB 3.2 + DP Alt-Mode | 主线 USB3 完善，PS5169 Type-C Mux/Redriver 需移植或先降级仅跑 USB2/3 | ★★★☆☆ |
| **充电与双电量计** | `PM8150B` SMB5 + **双 `ti,bq2597x` 电荷泵**（`qupv3_se15_i2c@0x66` 主从）+ 双 FuelGauge（`0-0055`、`7-0055`） | `dagu` 为 10000mAh 双电芯/双路方案 | 主线 `pmi8998`/`qcom-battmgr` 可提供基础充放电与电量上报；**67W 私有快充协议很难在主线还原** | ★★★★☆ |
| **磁吸键盘 MCU** | **`nanosic,803`**（`qupv3_se2_i2c@0x4c`，`sleep=TLMM 155`，霍尔 `TLMM 110/121`） | 小米专用 MCU | 主线无驱动；需移植 `nanosic_803` 驱动或走内核 HID 桥接（**原厂在线加密验签难以保留**） | ★★★★☆ |
| **手写笔无线充** | **`idt,p9418`**（`qupv3_se8_i2c@0x3b`） | 专用无线充 IC | 主线无驱动，需单独移植 I2C 控制驱动 | ★★★☆☆ |
| **传感器** | STMicro `lsm6dso`（IMU）+ `ak0991x`（磁力计）+ 霍尔 | 同属 QCOM SEE | 可走主线 `qcom_q6v5_pas` + `ssc`/IIO 传感器 HAL 适配 | ★★★☆☆ |
| **相机 / TEE 人脸** | 后置 `s5kjn1` + `ov02b1b`，前置 `imx596` | `dagu` 无侧边指纹，仅依赖前摄人脸 | **主线高通 CamX/CHI 闭源 ISP 不可用**（相机与原厂 TEE 人脸大概率长期不可用，仅可能用软解或放弃） | ★★★★★（极高/阻塞） |

---

## 3. 分阶段实施路线图（供新窗口按步推进）

> [!TIP]
> 每一阶段都必须有明确的**可观测验收标准**，未达成上一阶段不进入下一阶段，且全程使用 `fastboot boot` 临时引导保护现网系统。

### 阶段 0：隔离环境搭建与参考仓库研读（0.5 天）
1. 创建隔离目录 `/home/miku1598/mainline_6_18_dagu/`，克隆 Linux `6.18.x` 主线树与参考仓库 `https://github.com/Lw5959/xiaomi-elish-linux-6.18`、`https://github.com/sm8250-mainline/linux`。
2. 完整拆解 `Lw5959/xiaomi-elish-linux-6.18` 的：
   - 内核 defconfig（Android Binder、ASHMEM/memfd、EROFS、F2FS、PSI、BPF、DRM/MSM、Turnip 所需选项）；
   - ramdisk early-mount 注入机制（如何“零分区侵入”覆盖 `/vendor/lib64/egl`、`/vendor/bin/hw/*` 与 VINTF manifest）；
   - 自研用户态 AIDL HAL 源码结构（`IComposer3`、`AIMapper`、`IAllocator`、Audio/Power/Light/Health/Sensors 垫片）。

### 阶段 1：最小主线内核点亮 + 串口/USB ADB/RNDIS Shell（2~4 天）
1. 基于 `sm8250-xiaomi-elish.dts` 派生 `sm8250-xiaomi-dagu.dts`（先保留 SoC/PMIC/UFS/USB/SimpleFB）。
2. 编译 `Image.gz` + `sm8250-xiaomi-dagu.dtb`，打包成独立实验镜像 `boot_mainline_stage1.img`（内含最小调试 ramdisk 或 initrd），通过 `fastboot boot` 临时引导。
3. **验收**：USB Gadget（ADB 或 RNDIS/SSH）可连入主机，获得 `uname -a` 显示 `Linux 6.18.x`，`dmesg` 正常探测 UFS、PMIC、Q6 remoteproc。

### 阶段 2：点亮 `L81A` Dual-DSI 120Hz 面板 + 双 `ktz8866` 背光 + `Himax HX83121A` 触控（4~7 天）
1. 移植 `dsi-panel-l81a-42-04-0a-video.dtsi` 的初始化命令序列与 DSC 1.1 时序参数到主线 DRM Panel 驱动（`panel-xiaomi-dagu-l81a.c`），验证 `drm/msm` DPU1 + Dual-DSI 成功点亮 `1600×2560 @ 60/120Hz`。
2. 启用主线 `ktz8866` 驱动控制双路背光（`se11@0x11` + `se9@0x11`），实测亮度调节无闪烁、无半边暗。
3. 将 `Himax HX83121A` SPI 触控驱动移植到 Linux 6.18 Input 子系统（顺带合入 `0x10007414 = 0xA88AA88A` 二代笔初始化补丁），实测 `evtest` 正常上报手指触摸与笔坐标。
4. **验收**：`modetest` 彩条 120Hz 正常显示 + 背光平滑可调 + `evtest` 触控无丢点。

### 阶段 3：零分区侵入叠加挂载 + Mesa Turnip + AIDL 图形 HAL 拉起澎湃 OS 4 桌面（5~10 天）
1. 复用/适配 `Lw5959` 方案的 Mesa（Android 交叉编译的 `vulkan.freedreno.so` Turnip + Zink/GLES）与自研 AIDL 图形 HAL（`IComposer3`、`AIMapper`、`IAllocator`）。
2. 构建专用 ramdisk：开机早期 `mount --bind` / `overlayfs` 注入主线版 HAL、VINTF manifest、Mesa 库与必要 `sepolicy`/Permissive 启动参数，**零修改挂载现有 `super` 分区**（注意数据加密兼容：临时测试需先确认 userdata 解密或独立测试分区，**严禁清空用户主力 userdata**）。
3. **验收**：`SurfaceFlinger` 启动成功，进入澎湃 OS 4 桌面，120Hz 流畅渲染，Vulkan/GLES 3D 与模糊效果正常。

### 阶段 4：外设逐项补齐（按优先级，长期迭代）
1. **P0（基础可用）**：`ath11k` Wi-Fi + `hci_qca` 蓝牙 + 基础 USB 充电与电量上报 + `cs35l41` 四扬声器 ALSA/Audio HAL + `lsm6dso` 自动旋转。
2. **P1（平板体验）**：`nanosic,803` 磁吸键盘驱动（HID 化）+ `idt,p9418` 手写笔无线充 + `ps5169` USB 3.2/DP Alt-Mode 输出。
3. **P2（高难/长期课题）**：SELinux `Enforcing` 收敛、FBE 加密恢复、高功率快充协议逆向、主线相机 `libcamera`/ISP。

---

## 4. 风险与现实预期（开工前务必对齐）

1. **短中期无法替代 v14 主力包**：
   - 主线 6.18 路线**几乎必然短期丧失**：原厂相机（CamX 闭源 ISP）、原厂 TEE 人脸识别（注意 `dagu` **没有** `elish` 的侧边 FPC 指纹！生物解锁在主线 6.18 下会比 `elish` 更受限）、67W 小米私有快充握手、SELinux `Enforcing`、以及磁吸键盘在线加密验签。
2. **数据安全红线**：
   - `Lw5959` 方案在临时引导测试时关闭了 FBE 加密；如果在已有加密数据的主力机上测试，**千万不要随便触发 `fastboot -w` 或误格 userdata**，建议在完全备份数据后，或使用独立外置/测试环境推进。
3. **与 v14 主力线的分工建议**：
   - **主窗口 / 主力分支**：继续维护基于 `4.19.325 + 29 AIDL 桥接` 的 v14 全功能日常包（[HANDOVER_REPORT.md](file:///c:/Users/84637/Desktop/移植/dagu_os4_sheng_release/HANDOVER_REPORT.md)）。
   - **独立新窗口 / 实验分支**：只阅读本蓝图（`dagu_mainline_6_18_research/DAGU_LINUX_6_18_BLUEPRINT.md`），在完全独立的 `/home/miku1598/mainline_6_18_dagu/` 目录开展 Linux 6.18 主线攻关，两线互不污染。
