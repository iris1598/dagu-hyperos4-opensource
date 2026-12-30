# Linux 4.19.325 Kernel Patches for Xiaomi Pad 5 Pro 12.4 (`dagu`) on HyperOS 4 / Android 17

## 上游基线

- **内核仓库**：`https://github.com/LineageOS/android_kernel_xiaomi_sm8250.git`
- **基线分支 / Commit**：`lineage-24.0` @ `e581642becc45d61f36136f36db9f9b19c74b434`
- **KernelSU-Next（可选）**：`https://github.com/KernelSU-Next/KernelSU-Next.git` @ `e5f5ec99`（非 KPROBES 手动 Hook，配套管理器 `KernelSU_Next_v3.4.2_33355-release.apk`）

## 补丁内容概览

- `patches/series/0001~0044` & `patches/dagu_4.19.325_a17_combined.patch`：
  - **基础适配（`0001~0014`）**：
    1. Android 17 BPF / `netd` / `uprobestatsbpfloader` / HyperOS 4 `miuitcptracker` 内核版本伪装（仅针对特定进程，不影响普通用户态 `uname`）
    2. 回溯 `kshrink_slabd`、`ntsync`、HyperOS 4 官方 `MILLET`（同时兼容 netlink 29 与 31）、`MI_RECLAIM`、`SF_BINDER`
    3. 修复二代灵感触控笔配置与连接策略（参考 Kaniruka）
    4. 恢复小米显示/背光 sysfs 节点（`brightness_clone`、`disp_param`、`wp_info`）与 `dualktz8866` 注册
    5. `qcacld-3.0` 优先读取 `wlan/qca_cld/qca6390/WCNSS_qcom_cfg.ini` 与 `wlan_mac.bin` 回退；禁用 `CONFIG_ESOC` / `CONFIG_US_PROXIMITY` 等非 `dagu` 手机外设
  - **性能特性回溯、HyperOS 4 对齐与稳定性修复（`0015~0044`）**：
    6. **ThinLTO 与底层硬件加速**：修复 `himax_common.c` / `nt36xxx.c` 越界写 `.bss` 根因后重新开启 **Clang ThinLTO**（关闭 CFI/SCS/DEBUG_INFO，未压缩 `Image` ~47.07 MiB、ARM64 header `< 58 MiB`，严格满足 64 MiB ABL 限制）；回溯 `ARM64_CNP` 共享 TLB、`lz4armv8` NEON 解压、`arm64/lib` 统一优化 `memcpy/memmove/memset`、`TEO` cpuidle 调速器及默认 `BBR` + `FQ` + `CAKE`
    7. **Android 17 系统调用与 ZRAM/Zstd 升级**：回溯 `pidfd_getfd` (438)、`faccessat2` (439)、`MADV_COLD`/`MADV_PAGEOUT`/`process_madvise` (440)、`process_mrelease` (448)、`futex_waitv` (449)；升级 **Linux 6.1 Zstd** 与 **`CONFIG_ZRAM_MULTI_COMP`**（主算法保持 `lzo-rle`，预注册 `#1: zstd` 二级重压通道，默认 `vm.page-cluster=0`）
    8. **无锁缺页与内存/I/O 对齐**：移植 **`CONFIG_SPECULATIVE_PAGE_FAULT`**（适配 `mmap_lock` 与并发审计加固，实机命中率 `> 95%`）；移植 HyperOS 4 `cma_balance`（开机 24s 门控 + 预读/swap 分流）与 `mem-hooks`（`process_madvise` 跨进程共享页回收）；关闭 `CONFIG_BLK_WBT`、开启 `CONFIG_RCU_BOOST=y` (`500ms`)、关闭 `SCHED_AUTOGROUP` 与 `AUDITSYSCALL`（保留 `CONFIG_AUDIT=y`）
    9. **HyperOS 4 前台调度联动**：移植对齐 `sheng` OS4.0.4.0 的 `CONFIG_MI_BINDER_PRIO`（桌面 / `wmshell.main` / `passBlur` / `RenderThread` / `hwservicemanage` / `cameraserver` RT 提权）与 `CONFIG_BINDER_OPT`（含 `cpuset/top-app` RCU 无锁 `prefer_idle` 兜底）
    10. **驱动与文件系统稳定性修复**：修复 EROFS 跨页内联软链、`qcacld-3.0` 零字节分配、`dsi_panel_mi` LHBM 缺失寄存器读取、`smb5` 不支持节点日志、`idtp9418` switch fallthrough 与 THP 关闭时 `madvise` 尾页隔离问题
    11. **纯净量产命名与冗余调试清理（`0044`）**：移除上游 `localversion-cip`/`localversion-st`，标准版与 KSU 版统一采用 GKI 风格 `4.19.325-android11-8-gdagu599e21bd5-ab20261230-4k`（不暴露 `ksun`）；关闭 5 项非高通调试/产线测试开关（`SCSI_LOGGING`、`VIDEO_ADV_DEBUG`、`VSERVICES_LOCK_DEBUG`、`USB_EHSET_TEST_FIXTURE`、`USB_LINK_LAYER_TEST`，保留高通 4.19 BSP 必需的 `IPC_LOGGING` 与 `SPMI_MSM_PMIC_ARB_DEBUG`）
- `patches/dagu_4.19.325_ksu_next_hooks.patch`：
  - 在 `fs/{exec,internal,namespace,open,read_write,stat}`、`drivers/input/input.c`、`kernel/reboot.c`、`drivers/{Kconfig,Makefile}` 中的 KernelSU-Next 手动 Hook（已变基适配 `faccessat2` 的 `do_faccessat_flags`）

## 复现编译步骤

```bash
# 1. 拉取 LineageOS 上游基线
git clone https://github.com/LineageOS/android_kernel_xiaomi_sm8250.git -b lineage-24.0
cd android_kernel_xiaomi_sm8250
git checkout e581642becc45d61f36136f36db9f9b19c74b434

# 2. 应用 dagu Android 17 / HyperOS 4 补丁（--keep-cr 兼容上游 Himax 驱动的 CRLF 换行）
git am --keep-cr /path/to/kernel/patches/series/*.patch
# （或 git apply /path/to/kernel/patches/dagu_4.19.325_a17_combined.patch）

# 3. [可选] 集成 KernelSU-Next
git clone https://github.com/KernelSU-Next/KernelSU-Next.git
git -C KernelSU-Next checkout e5f5ec99
ln -s ../KernelSU-Next/kernel drivers/kernelsu
git apply /path/to/kernel/patches/dagu_4.19.325_ksu_next_hooks.patch

# 4. 复制配置并编译（推荐 Clang 19 / LLVM）
mkdir -p out
cp /path/to/kernel/configs/dagu_4.19.325_a17.config out/.config
# 若编译 KSU 版请改用 dagu_4.19.325_a17_ksu.config
make -j$(nproc) O=out ARCH=arm64 LLVM=1 LLVM_IAS=1 LOCALVERSION="" olddefconfig
make -j$(nproc) O=out ARCH=arm64 LLVM=1 LLVM_IAS=1 LOCALVERSION="" Image dtbs
```

将生成的 `out/arch/arm64/boot/Image` 与 `dagu` 原厂 `OS2.0.10.0` 的 `boot.img` ramdisk 打包即可得到 `boot.img` / `boot_ksu.img`。
