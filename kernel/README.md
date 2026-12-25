# Linux 4.19.325 Kernel Patches for Xiaomi Pad 5 Pro 12.4 (`dagu`) on HyperOS 4 / Android 17

## 上游基线

- **内核仓库**：`https://github.com/LineageOS/android_kernel_xiaomi_sm8250.git`
- **基线分支 / Commit**：`lineage-24.0` @ `e581642becc45d61f36136f36db9f9b19c74b434`
- **KernelSU-Next（可选）**：`https://github.com/KernelSU-Next/KernelSU-Next.git` @ `e5f5ec99`（非 KPROBES 手动 Hook，配套管理器 `KernelSU_Next_v3.4.2_33355-release.apk`）

## 补丁内容概览

- `patches/series/0001~0014` & `patches/dagu_4.19.325_a17_combined.patch`：
  1. Android 17 BPF / `netd` / `uprobestatsbpfloader` / HyperOS 4 `miuitcptracker` 内核版本伪装（仅针对特定进程，不影响普通用户态 `uname`）
  2. 回溯 `kshrink_slabd`、`ntsync`、HyperOS 4 官方 `MILLET`（同时兼容 netlink 29 与 31）、`MI_RECLAIM`、`SF_BINDER`
  3. 修复二代灵感触控笔配置与连接策略（参考 Kaniruka）
  4. 恢复小米显示/背光 sysfs 节点（`brightness_clone`、`disp_param`、`wp_info`）与 `dualktz8866` 注册
  5. `qcacld-3.0` 优先读取 `wlan/qca_cld/qca6390/WCNSS_qcom_cfg.ini` 与 `wlan_mac.bin` 回退
  6. 禁用 LTO/CFI/SCS 控制未压缩 `Image` < 64 MiB（适配 `dagu` ABL 限制），禁用 `CONFIG_ESOC` / `CONFIG_US_PROXIMITY` 等非 `dagu` 手机外设
- `patches/dagu_4.19.325_ksu_next_hooks.patch`：
  - 在 `fs/{exec,internal,namespace,open,read_write,stat}`、`drivers/input/input.c`、`kernel/reboot.c`、`drivers/{Kconfig,Makefile}` 中的 KernelSU-Next 手动 Hook

## 复现编译步骤

```bash
# 1. 拉取 LineageOS 上游基线
git clone https://github.com/LineageOS/android_kernel_xiaomi_sm8250.git -b lineage-24.0
cd android_kernel_xiaomi_sm8250
git checkout e581642becc45d61f36136f36db9f9b19c74b434

# 2. 应用 dagu Android 17 / HyperOS 4 补丁
git am /path/to/kernel/patches/series/*.patch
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
make -j$(nproc) O=out ARCH=arm64 LLVM=1 LLVM_IAS=1 olddefconfig
make -j$(nproc) O=out ARCH=arm64 LLVM=1 LLVM_IAS=1 Image dtbs
```

将生成的 `out/arch/arm64/boot/Image` 与 `dagu` 原厂 `OS2.0.10.0` 的 `boot.img` ramdisk 打包即可得到 `boot.img` / `boot_ksu.img`。
