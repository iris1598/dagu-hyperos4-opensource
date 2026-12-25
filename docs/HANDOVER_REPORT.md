# Xiaomi Pad 5 Pro 12.4 (`dagu`) 移植 HyperOS 4.0.4.0 (`sheng` / Android 17) 完整修改记录与交接报告（v16 完整主力版，含 MSLG PC 引擎）

> **交接定位**：本文档可直接作为新会话 / 协作者的唯一上下文入口。所有路径、命令、文件差异、哈希值均基于 `2026-12-22` 实际磁盘状态与真机实测结果核验，保证 **100% 可复现**。

---

## 1. 项目总览与当前状态（v16 真机实测全绿）

| 项目 | 详情 |
| --- | --- |
| **目标设备（底包 Base）** | Xiaomi Pad 5 Pro 12.4（`dagu`，`22081281AC`，SM8250 / `kona`，VNDK 30 / FCM 5，原厂 `OS2.0.10.0.ULZCNXM` / Android 14） |
| **移植源包（原包 Port）** | Xiaomi Pad 6S Pro 12.4（`sheng`，`OS4.0.4.0.XNXCNXM`，Android 17 / SDK 37，`CP2A.260605.016`） |
| **自定义内核** | Linux `4.19.325`（基于 `lineage-24.0` SM8250 树，分支 `dagu-a17-hyperos`，HEAD `2500e53e2b`，`boot.img` v13） |
| **运行态实测** | `sys.boot_completed=1`，`SELinux=Enforcing`，**0 次 `system_server` 崩溃**，**0 次 ANR**，**0 条 `hw-Parcel` 报错**，**30 个桥接进程（29 `.bridge` + `port-bridge`）稳定在线**，SELinux AVC 从初版 `2,834` 压降至 **`562`（降幅 80%）**，`android.system.suspend-service` 报错从 `1,441` 压降至 **`80`（降幅 94.4%）** |
| **已真机验证功能** | 桌面/锁屏/人脸解锁（`Biometric.apk`）、二代灵感触控笔书写与磁吸配对、拔电秒断充与 67W `USB_PD` 快充、磁吸键盘在线密钥验签（`Check keyboard PASS with online key`）、B 站硬件 HDR10 播放（`DEVICE` overlay + `BT2020_ITU_PQ` + `DISPLAY_P3` + 10-bit HEVC 硬解）、原生 Android 17 `ThermalHAL AIDL V3`（27 路真实传感器温度）、`dagu` 修补版 `MiuiCamera.apk` 拍照/录像、11-bit `2047` 亮度曲线与自动亮度、**完整 MSLG PC 级应用引擎（实测 `CAJViewer PC` 启动运行成功，`mslgrootfs`/`loop49`/`loop50` 正常挂载，兼容 `WPS Office PC` 与中望 CAD PC）**、全部 `build.prop` `dagu` 身份与硬件参数对齐 |

---

## 2. 环境与目录地图（Windows + WSL2 Debian）

> [!IMPORTANT]
> **铁律**：所有 Android 分区解包/修改/打包必须在 **WSL2 ext4**（`/home/miku1598/...`）下完成，**严禁**把分区解压到 Windows NTFS `/mnt/c`（会丢失 Linux 权限、软链与大小写敏感）。PowerShell 5.1 不支持 `&&`/`||` 且双引号会展开 `$var`，复杂脚本一律写 `.sh`/`.py` 文件后用 `wsl -d Debian -e bash -c "sed 's/\r$//' /mnt/c/.../foo.sh | bash"` 执行。

| 用途 | 路径 |
| --- | --- |
| **Windows 工作根目录** | `c:\Users\84637\Desktop\移植` |
| **最终可刷发布目录** | `c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\`（含 `super.img`、`boot.img`、`vendor_boot.img`、`dtbo.img`、`vbmeta.img`、`vbmeta_system.img`、`twrp_debug.img`） |
| **底层产物目录** | `c:\Users\84637\Desktop\移植\dagu_os4_bottom_layer\`（含 `vendor_dagu_os4_aidl.img`、`boot_dagu_v13_os2.img` 等） |
| **RomForge 打包脚本** | `c:\Users\84637\Desktop\移植\tools\romforge\wsl_scripts\`（`fs_tools.py`、`lp_tools.py`） |
| **WSL2 主工程目录** | `/home/miku1598/romforge_projects/dagu_os4_sheng/` |
| **— 7 分区目标工作目录** | `work/target_{system,system_ext,product,mi_ext,mi_product,vendor,odm}/` |
| **— 原包对照目录（`sheng`）** | `work/port/{system,system_ext,product,mi_ext,mi_product,vendor,odm}/` |
| **— 底包对照目录（`dagu`）** | `work/base/{system_a,system_ext_a,product_a,vendor_a,odm_a}/` |
| **— 分区 fs_config & 布局** | `work/config/`（`dagu_os4_super_layout.json`、`product_fs_config`、`target_vendor_fs_config`、`mi_ext_fs_config`、`system_fs_config`、`system_ext_fs_config`） |
| **— 镜像暂存区** | `super_stage/`（`{system,system_ext,product,vendor,odm,mi_ext,mi_product}_a.img`、`super.sparse.img`） |
| **— AIDL 桥接 SDK 与源码** | `bridge_sdk/`（`src/*.c`、`include/`、`lib64/`、`bin/`、`build_bridge.sh`） |
| **— APK 修补与签名工作区** | `patch_work/`（`fw14/`、`ov_base/`、`cam_base/`、`out/`、`dagu_port.jks`） |
| **WSL2 内核源码树** | `/home/miku1598/kernel_work/kernel_xiaomi_sm8250`（分支 `dagu-a17-hyperos`） |
| **历史脚本与日志目录** | `C:\Users\84637\.gemini\antigravity\brain\caad5104-ca80-42fb-8915-0bcc250301f8\scratch\` |

---

## 3. 交付镜像清单与校验值（`dagu_os4_sheng_release`）

| 文件名 | 大小（Bytes） | SHA256 前 16 位 | 来源 / 说明 |
| --- | ---: | --- | --- |
| `super.img` | `~7.8 GB`（Sparse） | `6528d0e6c3598142` | Sparse EROFS（`lz4hc,9`），实际占用 `8,374,980,608 / 9,126,805,504`（余量 **~717 MiB**） |
| `boot.img` | `68,067,328` | `0632965c0656a696` | `dagu` OS2 ramdisk + 自编译 4.19.325 v13 内核（HEAD `2500e53e2b`） |
| `vendor_boot.img` | `1,626,112` | `0fb21afe5e1183d1` | `dagu` 配套 `vendor_boot`（支持 EROFS + 禁用 AVB） |
| `dtbo.img` | `33,554,432` | `184e68dfad422f9a` | `dagu` 原厂/配套 `dtbo` |
| `vbmeta.img` | `8,192` | `af6ab7aa1047ba50` | `--disable-verity --disable-verification` |
| `vbmeta_system.img` | `4,096` | `d2908356167a73d4` | `--disable-verity --disable-verification` |
| `twrp_debug.img` | `201,326,592` | `accec1c67fb1197a` | 调试用 TWRP 镜像（非必刷） |

`super.img` 内部分区尺寸（Slot A）：`odm_a` (`465,915,904`，含 MSLG PC 引擎)、`product_a` (`5,010,960,384`)、`system_a` (`959,287,296`)、`system_ext_a` (`956,698,624`)、`vendor_a` (`837,787,648`)、`mi_ext_a` (`141,389,824`)、`mi_product_a` (`4,096`)。

---

## 4. 全 7 分区逐文件完整对比记录（对比 `sheng` 原包 / `dagu` 底包）

### 4.1 `system`（`target_system` vs `port/system`，共 4,533 文件：新增 3 / 删除 0 / 修改 4）
- **新增（3）**：
  - `+ system/etc/selinux/mapping/30.0.cil`（`125,427 B`）：补齐 VNDK 30 平台 SELinux 映射，并补充 Android 17 新域映射（`platform_app_36 -> platform_app_30_0`、`priv_app_36 -> priv_app_30_0`、`untrusted_app_34 -> untrusted_app_30_0`），解决 `com.xiaomi.devauth` 与新 SDK App 访问旧 vendor HAL/HWService 权限问题。
  - `+ system/etc/selinux/mapping/30.0.compat.cil`（`2,849 B`）：VNDK 30 SELinux 兼容映射。
  - `+ system/etc/vintf/compatibility_matrix.5.xml`（`124,003 B`）：补回 Android 11 / FCM 5 兼容矩阵（供 `dagu` vendor FCM 5 校验）。
- **修改（4）**：
  - `M system/build.prop`：仅 1 处改动，`ro.miui.audio.policy.engine.odm=true` -> `false`（`dagu` `odm` 无新式音频策略引擎，必须回退到 `vendor` 音频策略）。
  - `M system/etc/selinux/plat_sepolicy.cil`：v8 已移除调试规则 `DAGU_EARLY_LOGCAT_DEBUG_V1`，与原包仅末尾多 1 个换行符，保持干净。
  - `M system/etc/vintf/compatibility_matrix.7.xml` & `compatibility_matrix.device.xml`：调整 HAL 要求以兼容 `dagu` SM8250 硬件与 AIDL 桥接。

### 4.2 `system_ext`（`target_system_ext` vs `port/system_ext`，共 3,497 文件：新增 3 / 删除 0 / 修改 2）
- **新增（3）**：
  - `+ apex/com.android.vndk.v30.apex`（`114,438,144 B`）：注入 VNDK v30 运行时 APEX，供 `dagu` `vendor`（API 30）链接器与旧二进制运行。
  - `+ etc/selinux/mapping/30.0.cil`（`8,711 B`）& `+ etc/selinux/mapping/30.0.compat.cil`（`214 B`）：`system_ext` 侧 VNDK 30 SELinux 映射。
- **修改（2）**：
  - `M etc/init/hyper_bpfloader.rc`：注释掉 `reboot_on_failure reboot,hyper-bpfloader-failed`，防止 4.19 内核下非关键 BPF 程序触发无限重启。
  - `M etc/vintf/manifest.xml`：在 `<vendor-ndk>` 中新增 `<version>30</version>` 声明。

### 4.3 `product`（`target_product` vs `port/product`，交叉对照 `base/product_a`，共 1,512 文件：新增 5 / 删除 10 / 修改 8）

> [!CAUTION]
> **用户明确红线（交接必读）**：
> 1. **严禁擅自往 `etc/device_features/dagu.xml` 添加 `sheng` 独有的特性键**（`dagu` 硬件没有的功能不要乱加）。
> 2. **严禁直接拿 `sheng` 的 `MiuiCamera.apk` 或 `AospFrameworkResOverlay.apk` / `MiuiFrameworkResOverlay.apk` 覆盖 `dagu`**——必须基于 `dagu` 底包文件打补丁适配 OS4。
> 3. **任何修改过的 `/product` APK 都必须执行 `zipalign -p -f 4` + `apksigner` V1+V2+V3 签名**，否则当 `ro.product.build.fingerprint` 变更或用户双清时，Android 17 `PackageManager` 会因 `No APK Signature Scheme v2 signature` 直接丢弃该 APK！

- **新增（5，均源自 `dagu` 底包）**：
  - `+ app/Biometric/Biometric.apk`（`107,195,762 B`，原样来自 `dagu` 底包，已清 Android 14 旧 `oat/`）：提供 `com.miui.face` 人脸解锁，实测正常。
  - `+ etc/device_features/dagu.xml`（`20,476 B`，用户整理的 `dagu` 机型特性表，保留原样未加多余键）。
  - `+ etc/displayconfig/display_id_4630946924038420097.xml`（`586 B`，**必须保持 `dagu` 原版，严禁加自闭合 `<highBrightnessMode enabled="false" />`**，否则 Android 17 `HighBrightnessModeData.java:118` 必抛 NPE 导致卡开机）。
  - `+ etc/displayconfig/resolution_switch_process_list_backup.xml`（`9,243 B`，原样来自 `dagu` 底包）。
  - `+ etc/selinux/mapping/30.0.cil`（`1,176 B`，原样来自 `dagu` 底包）。
- **删除（10）**：
  - `- app/Updater/{Updater.apk, oat/arm64/Updater.{odex,vdex}}`：用户手动精简系统更新器。
  - `- etc/device_features/sheng.xml`：移除 `sheng` 机型配置。
  - `- etc/displayconfig/{common_multi_factor_thermal_brightness_control.xml, display_id_4630947038039379843.xml, game_app_category_list_backup.xml, multi_factor_thermal_brightness_control.xml}`：移除 `sheng` 面板显示配置。
  - `- priv-app/MiuiCamera/oat/arm64/MiuiCamera.{odex,vdex}`：清除 `sheng` 旧 AOT 缓存，让 Android 17 ART 重新编译 `dagu` 修补版相机。
- **修改（8）**：
  - `M priv-app/MiuiCamera/MiuiCamera.apk`（`184,953,176 B`，基于 `dagu` 底包 `5.1.001370.1` 修补 + **V3 签名**）：
    - 在 `classes4.dex` -> `com/xiaomi/compat/camera2/CameraConstructCompat.smali` 中补齐 Android 16/17（`SDK_INT > 35`）的 **21 参数 `StreamConfigurationMap.<init>` 反射分支**（对齐 `sheng` OS4 `up/b.smali`），彻底修复 `NoSuchMethodException` 闪退；`classes4.dex` 与 `resources.arsc` 保持 `ZIP_STORED`，`zipalign -p 4` + `apksigner` V1+V2+V3 签名。
  - `M overlay/AospFrameworkResOverlay.apk`（`35,001,222 B`，基于 `dagu` 底包反编译修补 + **V3 签名**）：
    - 使用 `apktool 2.7.0` + `fw14` 框架（`--use-aapt2`）新增 HyperOS 4 改名后的亮度键：`config_screenBrightnessSettingMaximum_hyper=2047`、`Default_hyper=307`、`Minimum_hyper=8`、`Dim_hyper=8`、`config_brightnessRampRateFast=0.415903` 等（适配 `dagu` 11-bit 背光）；`resources.arsc` 保持 `ZIP_STORED` + V1+V2+V3 签名。
  - `M overlay/MiuiFrameworkResOverlay.apk`（`12,634 B`，基于 `dagu` 底包反编译修补 + **V3 签名**）：
    - 补齐 OS4 新增的 `config_GammaLinearConvertA/B/C/RValue`、`config_bcbc_max_increase_brt`、`config_allow_fast_rate_time`、`config_minimumLuxLevel/NitsLevel`，保留 `config_backlightBit=11`、`config_support_hbm=false`、`2047` 亮度级；`resources.arsc` 保持 `ZIP_STORED` + V1+V2+V3 签名。
  - `M overlay/DevicesOverlay.apk`（`12,400,093 B`）& `M overlay/DevicesAndroidOverlay.apk`（`16,892 B`）：完整替换为 `dagu` 底包原版。
  - `M etc/displayconfig/rhythmic_app_category_list_backup.xml`（`2,120 B`）：来自用户整理的 `dagu` 显示配置。
  - `M etc/selinux/product_sepolicy.cil`：末尾追加 `DAGU_A17_SELINUX_COMPAT_V7` 与 `V9`（`cameraserver`、`platform_app_36`/`system_app`、`joyose_app`、`mslg_app` 访问 `hyperos_cust_feature_resolve_service`/`mcd_data_file`/`vendor_turbosched_prop`、`priv_app`/`permissioncontroller_app`/`radio`/`migt_file` 权限）。
  - `M etc/build.prop`（`14,233 B`）：**完整去除 `sheng` 残留并按 `dagu` 硬件参数对齐**：
    - 身份标识：`ro.product.product.name=dagu_cn`、`ro.product.build.fingerprint=Xiaomi/dagu_cn/miproduct:17/CP2A.260605.016/OS4.0.4.0.XNXCNXM:user/release-keys`、`ro.build.flavor=dagu_cn-user`、`ro.build.description=dagu-user 17 ...`、`persist.sys.support.mipp.device=dagu`、`persist.sys.support.sar.device=dagu`
    - 屏幕与核心：`ro.sf.lcd_density=320`、`persist.miui.density_v2=320`、`ro.miui.density.primaryscale=1.15`、`persist.sys.miui_animator_sched.bigcores=4-6`、`persist.sys.miui.sf_cores=4-7`、`persist.sys.perf.cgroup8250.stune=true`
    - 硬件对齐：`persist.sys.expend_min_ram_limit=2`（原 `7`）、禁用 `remote_provisioning.strongbox.rkp_only`（无 StrongBox）、关闭 QCA6390 不支持的 BT LE Audio（`bap`/`ccp`/`csip`/`hap`/`mcp`/`vcp=false`）及 `aptxadaptiver2_2`、`voipleawar`，补回 `dagu` 底包 `display_camera_fps_enable`、`dolby_vision_omx`、`vpp`、A2DP/HID/PBAP 属性；保持 `ro.millet.netlink=31`（与自定义内核 `NETLINK_MILLET 31` 一致）。
- **备注（`data-app`）**：为腾出空间将完整 `479 MB` MSLG PC 引擎打入 `/odm`，已按用户要求移除 `/product/data-app/{WpsLauncher,CAJLauncher}` 两个可卸载预装包（保留其余 **34/36** 个 `data-app`，且原 APK 完整保留在 `work/port/product/data-app/`，用户 `/data/app` 中已安装版本不受影响且可随时从应用商店重装）。

### 4.4 `mi_ext`（`target_mi_ext` vs `port/mi_ext`，共 74 文件：新增 0 / 删除 0 / 修改 1）
- `M etc/build.prop`：
  - `ro.product.mod_device=sheng` -> `ro.product.mod_device=dagu`
  - `ro.vendor.build.ab_ota_partitions` 修正为 `dagu` 实际 A/B 分区列表（去除 `init_boot`/`system_dlkm`/`vendor_dlkm`/`shrm`/`cpucp` 等 `sheng` 独有分区）。

### 4.5 `mi_product`（`target_mi_product` vs `port/mi_product`，共 1 文件：无改动）

### 4.6 `vendor`（`target_vendor` vs `base/vendor_a`，共 3,165 文件：新增 34 / 删除 3 / 修改 5）
- **新增 29 个纯 C Bionic AIDL 桥接 / 原生服务二进制**（`bin/hw/*.bridge`，全部位于 `bridge_sdk/src/`，无 glibc 依赖，直连 `/system/bin/linker64` + `libbinder_ndk.so` + `libhidlbase.so`）：
  1. `android.hardware.boot-service.bridge` -> `android.hardware.boot.IBootControl/default` (V1)
  2. `android.hardware.dumpstate-service.bridge` -> `android.hardware.dumpstate.IDumpstateDevice/default` (V1)
  3. `android.hardware.health-service.bridge` -> `android.hardware.health.IHealth/default` (V2)
  4. `android.hardware.memtrack-service.bridge` -> `android.hardware.memtrack.IMemtrack/default` (V1)
  5. `android.hardware.power-service.bridge` -> `android.hardware.power.IPower/default` (V5)
  6. `android.hardware.thermal-service.bridge` -> `android.hardware.thermal.IThermal/default` (**原生 Android 17 AIDL V3**，直读 `/sys/class/thermal/thermal_zone*` 与 `cooling_device*`，实测 27 路实时温度)
  7. `vendor.dolby.dms-service.bridge` -> `vendor.dolby.dms.IDms/default` (V1)
  8. `vendor.qti.hardware.alarm-service.bridge` -> `vendor.qti.hardware.alarm.IAlarm/default` (V1)
  9. `vendor.qti.hardware.display.config-service.bridge` -> `vendor.qti.hardware.display.config.IDisplayConfig/default` (V12)
  10. `vendor.qti.hardware.perf2-service.bridge` -> `vendor.qti.hardware.perf2.IPerf/default` (V1)
  11. `vendor.qti.hardware.sensorscalibrate-service.bridge` -> `vendor.qti.hardware.sensorscalibrate.ISensorsCalibrate/default` (V1)
  12. `vendor.qti.hardware.servicetrackeraidl-service.bridge` -> `vendor.qti.hardware.servicetrackeraidl.IServicetracker/default` (V1)
  13. `vendor.qti.hardware.soter-service.bridge` -> `vendor.qti.hardware.soter.ISoter/default` (V1)
  14. `vendor.qti.qccvndhal_aidl-service.bridge` -> `vendor.qti.qccvndhal_aidl.IQccvndhal/default` (V2)
  15. `vendor.qti.sla.service-service.bridge` -> `vendor.qti.sla.service.ISlaAIDLService/default` (V1)
  16. `vendor.xiaomi.hardware.aidl.midevauth-service.bridge` -> `vendor.xiaomi.hardware.aidl.midevauth.IMidevauthService/default` (V1，磁吸键盘在线密钥验签)
  17. `vendor.xiaomi.hardware.aidl.mtdservice-service.bridge` -> `vendor.xiaomi.hardware.aidl.mtdservice.IMTService/default` (V1)
  18. `vendor.xiaomi.hardware.aidl.tidaservice-service.bridge` -> `vendor.xiaomi.hardware.aidl.tidaservice.ITidaService/default` (V1)
  19. `vendor.xiaomi.hardware.blackbox-service.bridge` -> `vendor.xiaomi.hardware.blackbox.IBlackboxImpl/default` (V1)
  20. `vendor.xiaomi.hardware.display.mihwcextension-service.bridge` -> `vendor.xiaomi.hardware.display.mihwcextension.IMiHwcExtension/default` (V3)
  21. `vendor.xiaomi.hardware.displayfeature_aidl-service.bridge` -> `vendor.xiaomi.hardware.displayfeature_aidl.IDisplayFeature/default` (V2)
  22. `vendor.xiaomi.hardware.keyboardnanoapp_aidl-service.bridge` -> `vendor.xiaomi.hardware.keyboardnanoapp_aidl.IKeyboardNanoapp_aidl/default` (V1)
  23. `vendor.xiaomi.hardware.mfidoca-service.bridge` -> `vendor.xiaomi.hardware.mfidoca.IFidoService/default` (V1)
  24. `vendor.xiaomi.hardware.micharge-service.bridge` -> `vendor.xiaomi.hardware.micharge.IMiCharge/default` (V2，67W 快充 + 拔电秒断充)
  25. `vendor.xiaomi.hardware.misys-service.bridge` -> `vendor.xiaomi.hardware.misys.core.IMiSysCore/default` (V1) + `vendor.xiaomi.hardware.misys.common.IMiSysImpl/default` (V3，v8 修复 `+8` 结构体偏移)
  26. `vendor.xiaomi.hardware.mlipay-service.bridge` -> `vendor.xiaomi.hardware.mlipay.IMlipayService/default` (V1)
  27. `vendor.xiaomi.hardware.uniperf-service.bridge` -> `vendor.xiaomi.hardware.uniperf.IUniperf/default` (V1)
  28. `vendor.xiaomi.hw.touchfeature-service.bridge` -> `vendor.xiaomi.hw.touchfeature.ITouchFeature/default` (V1，二代手写笔通信)
  29. `vendor.xiaomi.sensor.citsensorservice-service.bridge` -> `vendor.xiaomi.sensor.citsensorservice.ICitSensorService/default` (V1)
- **其余新增（5）**：
  - `+ etc/init/dagu_aidl_bridges.rc` & `+ etc/init/android.hardware.thermal-service.bridge.rc`
  - `+ etc/vintf/manifest/dagu_aidl_bridges.xml` & `+ etc/vintf/manifest/android.hardware.thermal-service.bridge.xml`（合计注册 30 个 AIDL 接口）
  - `+ etc/ueventd.rc`（从根目录 `/vendor/ueventd.rc` 迁移至 Android 15+ 规范路径 `/vendor/etc/ueventd.rc`）
- **删除（3）**：
  - `- etc/init/android.hardware.power-service.rc` & `- etc/vintf/manifest/power.xml`（由 `power-service.bridge` V5 替代）
  - `- ueventd.rc`（已迁至 `etc/ueventd.rc`）
- **修改（5）**：
  - `M build.prop`：保留全部 `dagu`/`kona`/`SM8250`/`22081281AC`/`Xiaomi Pad 5 Pro 12.4` 属性，末尾新增 12 条 HyperOS 4 底层特性属性（背景模糊、动态刷新率内容检测、电池健康/夜间充电/加速充电/高温保护、小米霍尔传感器、低延迟 K 歌与音效场景）。
  - `M etc/fstab.qcom`：改为双 **EROFS + EXT4** 无 AVB 挂载，新增 `mi_product` 挂载，`spunvm` 上下文修正为 `vendor_spunvm_file`。
  - `M etc/selinux/vendor_file_contexts` & `vendor_service_contexts`：声明 `dagu_aidl_bridge` 域与 30 个 AIDL 服务上下文。
  - `M etc/selinux/vendor_sepolicy.cil`：累积追加 `DAGU_A17_SELINUX_COMPAT_V1 ~ V9`（桥接域、Thermal AIDL V3、53 个 `dagu` `sysfs_wakeup` 节点标签 + `system_suspend -> sysfs_wireless_supply` 清零报错、`MSLG` PC 引擎全套运行权限与 `mslg_app`/`priv_app`/`system_app`/`misight` 权限），已通过 `secilc` 零报错编译校验。

### 4.7 `odm`（`target_odm` vs `base/odm_a`：新增 MSLG PC 级应用引擎 12 文件 / 删除 4 旧 sepolicy / 修改 `etc/build.prop`）
- **删除（4）**：移除旧的 4 个 `etc/selinux/precompiled_sepolicy*` 文件，确保 `init` 开机实时编译最新 CIL 策略。
- **新增（12，从 `port/odm` 移植完整 HyperOS 4 MSLG PC 引擎，ABI 最低要求 `Linux 3.7.0`，原生兼容 4.19.325 内核）**：
  - `bin/hw/mslgservice`（`20 KB`，`0755`）
  - `bin/{start-rootfs.sh, tar-rootfs.sh, losetup.sh, set_dns.sh, clear-wpsdata.sh, clear-cajdata.sh, clear-caddata.sh}`（`0755`）
  - `etc/init/mslgservice.rc`（`0644`）
  - `etc/assets/rootfs-26.04.02.tgz`（`52 MB`）、`etc/assets/mslgusrimg`（`427 MB` EROFS 镜像）、`etc/assets/md5.txt`
- **修改（1）**：`etc/build.prop` 追加 `ro.vendor.mslg.rootfs.version=rootfs-26.04.02.tgz`；同步更新 `work/config/odm_a_fs_config` 确保所有可执行文件与脚本保留 `0755` 权限。

---

## 5. 自定义内核变更记录（`/home/miku1598/kernel_work/kernel_xiaomi_sm8250`，分支 `dagu-a17-hyperos`）

在 `lineage-24.0`（Linux `4.19.325`，含 AOSP BPF backports）基础上，按时间顺序叠了 **13 个提交**（基线 `e581642bec` -> HEAD `2500e53e2b`）：

1. `e87bbefd52` — Android 17 BPF `uname` 版本伪装、HyperOS 内核配置及 Clang 19 编译修复
2. `04e018a485` — **Himax HX83121A 二代笔修复**（移植 Kaniruka 提交：补齐 `himax_set_pen_type_func`，识别 ROM 下发的 `0x12`，向寄存器 `0x10007414` 写入 `0xA88AA88A` + 30ms 回读校验/重试 + 唤醒恢复重下发 + 互斥保护）
3. `bd860db461` — 回移官方 `MI_RECLAIM`、`SF_BINDER`、`NEW_PEN_CONNECT_STRATEGY` 及原厂 RNDIS/RSEQ 配置
4. `4a38ace143` — 从小米最新开源 `shuntian-x-oss` 回移 `kshrink_slabd`、`ntsync` 及官方 Android 17 `MILLET`
5. `5d96a29a3c` — 关闭 LTO/CFI/SCS 控制 `Image` 在 64MiB ABL 限制以内，并加固早期 `millet_sendto_user` 空指针防护
6. `ce1130bfd7` — 修复开机动画崩溃（将 BPF uname 伪装限定为 `bpfloader`/`netbpfload`，关闭 `FUSE_BPF`，修复 `binder_wait_for_work` 钩子与 `cgroup_disable=pressure`）
7. `27ebda0d08` — 修复 `mi_binder_wait_for_work` 在 `binder_inner_proc_lock` 下的 NULL 解引用竞态
8. `7901c43798` — `qcacld-3.0` 优先读取 `wlan/qca_cld/qca6390/WCNSS_qcom_cfg.ini` 兼容小米原厂 vendor
9. `9772ce74f1` — 恢复小米 HyperOS 显示/背光 sysfs 节点（`brightness_clone`、`disp_param`、`wp_info`）并修复 `dualktz8866` 注册
10. `1124178a72` — 同时支持 `MILLET` netlink `29`（HyperOS 2）与 `31`（Android 17）+ `qca6390` `wlan_mac.bin` 回退
11. `0f4b9a904e` — 稳妥实用档对齐原厂 `OS2.0.10.0`（`PERF_CRITICAL_RT_TASK`、`BOOT_INFO`、`HWCONF_MANAGER`、`XLOGCHAR`、`THERMAL_DIMMING`、`HIMAX_INSPECT`、`FORTIFY_SOURCE`、`KPTI`）
12. `2925c5f11a` — 为 HyperOS 4 `miuitcptracker` BPF helper 扩展 kernel release 伪装
13. `2500e53e2b` — 为 Android 17 `netd` & `uprobestatsbpfloader`（25Q2+ `NetdUpdatable`）扩展 kernel release 伪装

---

## 6. 100% 可复现操作手册（新会话直接复用）

### 6.1 单改某一个分区并重打 `super.img`（以 `product` 为例，约 3~4 分钟）
现成脚本位于 `scratch/repack_v14_signed_apks.sh`（只打 `product`）和 `scratch/repack_v13_final.sh`（同时打 `vendor` + `mi_ext` + `product`）。核心命令：
```bash
P=/home/miku1598/romforge_projects/dagu_os4_sheng
RF=/mnt/c/Users/84637/Desktop/移植/tools/romforge/wsl_scripts
OUT_REL=/mnt/c/Users/84637/Desktop/移植/dagu_os4_sheng_release

# 1. 合并 file_contexts
cat "$P/work/target_system/system/etc/selinux/plat_file_contexts" \
    "$P/work/target_system_ext/etc/selinux/system_ext_file_contexts" \
    "$P/work/target_product/etc/selinux/product_file_contexts" \
    "$P/work/target_vendor/etc/selinux/vendor_file_contexts" > /tmp/dagu_all_fc

# 2. 打包目标分区为 EROFS (lz4hc,9) 并校验
python3 "$RF/fs_tools.py" repack "$P/work/target_product" "$P/super_stage/product_a.img" \
  --fs-type erofs --part-name product --compress lz4hc,9 \
  --fs-config "$P/work/config/product_fs_config" \
  --file-contexts /tmp/dagu_all_fc
fsck.erofs "$P/super_stage/product_a.img"

# 3. 合成 super.raw.img -> sparse super.img 并发布
python3 "$RF/lp_tools.py" build "$P/work/config/dagu_os4_super_layout.json" "$P/super_stage" "$P/super_stage/super.raw.img"
img2simg "$P/super_stage/super.raw.img" "$P/super_stage/super.sparse.img"
rm -f "$P/super_stage/super.raw.img"
cp -f "$P/super_stage/super.sparse.img" "$OUT_REL/super.img"
```

### 6.2 修改 SELinux CIL 后的必跑验证命令（打包前必须 `rc=0`）
```bash
P=/home/miku1598/romforge_projects/dagu_os4_sheng/work
grep -vE 'policycap (netlink_xperm|functionfs_seclabel)' \
  "$P/target_system/system/etc/selinux/plat_sepolicy.cil" > /tmp/plat_check.cil

secilc -m -M true -G -N -c 30 \
  /tmp/plat_check.cil \
  "$P/target_system/system/etc/selinux/mapping/30.0.cil" \
  "$P/target_system/system/etc/selinux/mapping/30.0.compat.cil" \
  "$P/target_system_ext/etc/selinux/system_ext_sepolicy.cil" \
  "$P/target_system_ext/etc/selinux/mapping/30.0.cil" \
  "$P/target_system_ext/etc/selinux/mapping/30.0.compat.cil" \
  "$P/target_product/etc/selinux/product_sepolicy.cil" \
  "$P/target_product/etc/selinux/mapping/30.0.cil" \
  "$P/target_vendor/etc/selinux/vendor_sepolicy.cil" \
  "$P/target_vendor/etc/selinux/plat_pub_versioned.cil" \
  -o /tmp/test_sepolicy.bin -f /dev/null
```

### 6.3 修改/重编 `/product` APK 与 Overlay 的标准流程（含 V1+V2+V3 签名）
- **签名密钥库**：`/home/miku1598/romforge_projects/dagu_os4_sheng/patch_work/dagu_port.jks`（alias：`daguport`，口令：`dagu1234`）
- **Overlay 反编译/回编译**（基于 `dagu` Android 14 底包框架 `patch_work/fw14/`）：
  ```bash
  apktool d -f -s -p "$PW/fw14" "$APK" -o "$DIR"
  apktool b --use-aapt2 -f -c -p "$PW/fw14" "$DIR" -o "$RAW_OUT"
  # 确保 resources.arsc 以 ZIP_STORED（无压缩）存回 APK 后再对齐签名
  ```
- **通用对齐 + 签名 + 校验**：
  ```bash
  zipalign -p -f 4 "$IN_APK" "$ALIGNED_APK"
  apksigner sign --ks "$PW/dagu_port.jks" --ks-key-alias daguport \
    --ks-pass pass:dagu1234 --key-pass pass:dagu1234 \
    --v1-signing-enabled true --v2-signing-enabled true --v3-signing-enabled true \
    --out "$OUT_APK" "$ALIGNED_APK"
  apksigner verify --min-sdk-version 30 --max-sdk-version 37 --verbose "$OUT_APK"
  ```

### 6.4 编译单个 AIDL 桥接二进制
```bash
/home/miku1598/romforge_projects/dagu_os4_sheng/bridge_sdk/build_bridge.sh \
  <binary_name> /home/miku1598/romforge_projects/dagu_os4_sheng/bridge_sdk/src/<source.c>
```
脚本内置 `readelf` 门禁，强制检查零 `GLIBC` / `__errno_location` / `__stack_chk` 符号且解释器为 `/system/bin/linker64`。

### 6.5 线刷命令（仅更新 `super.img` 保留数据 vs 完整首刷）
- **日常增量更新（保留数据）**：
  ```powershell
  fastboot flash super "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\super.img"
  fastboot reboot
  ```
- **首次完整刷入**：
  ```powershell
  fastboot --disable-verity --disable-verification flash vbmeta "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\vbmeta.img"
  fastboot --disable-verity --disable-verification flash vbmeta_system "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\vbmeta_system.img"
  fastboot flash boot "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\boot.img"
  fastboot flash vendor_boot "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\vendor_boot.img"
  fastboot flash dtbo "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\dtbo.img"
  fastboot flash super "c:\Users\84637\Desktop\移植\dagu_os4_sheng_release\super.img"
  fastboot -w
  fastboot reboot
  ```

---

## 7. 已知无害余项与后续待研判事项

### 7.1 当前保留的极少量无害余项
1. `android.system.suspend-service` 仅剩 `power_supply/idt/wakeup42`（80 条，因为原厂已有更具体的 `sysfs_wireless_supply` 标签，不影响休眠）。
2. `com.miui.powerkeeper` 开机后台线程寻找新平台 `IPowerModule` 报 1 次 `NoSuchElementException`，被自身 `JavaExceptionHandler` 捕获，进程持续正常运行。
3. `MiuiCamera.apk` 使用自签 V3 密钥后，OS4 `CamOpt_Service` 会跳过 `adjBoost` 提权（日志偶见 `Permission Denial: adjBoost`，不影响拍照/录像）。

### 7.2 后续待研判课题（用户已明确留待后期）
- **默认屏幕方向从竖屏改为横屏**：
  - `sheng` 是通过 `/odm/etc/build.prop` 设置 `ro.surface_flinger.primary_display_orientation=ORIENTATION_270` + `ro.minui.default_rotation=ROTATION_LEFT` 实现原生横屏 0°。
  - 在 `dagu` 上若启用该底层属性，**加速度计/陀螺仪/磁力计**需同步旋转 `/vendor/etc/sensors/config/sm8250_lsm6dso_0.json` 与 `sm8250_ak991x_0.json` 的 `.orient` 并提升 `"ver"` 刷新 persist 缓存；**核心难点**在于 `dagu` 闭源相机配置 `com.qti.sensormodule.dagu_*.bin` 按竖屏 0° 上报 `android.sensor.orientation`（后摄 `90` / 前摄 `270`），若不配套修正相机旋转角（或改写相机 HAL/框架适配层），相机与人脸识别画面会偏 90°。建议新会话专门针对此项做独立评估与实验分支测试。
