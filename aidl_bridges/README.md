# Pure-C Bionic AIDL Bridges for VNDK 30 -> Android 17 (HyperOS 4)

本目录包含 `dagu`（SM8250 / VNDK 30）在运行 HyperOS 4（Android 17 / SDK 37）时所需的 **29 个纯 C Bionic AIDL 桥接与原生 HAL 服务**。

## 为什么采用纯 C Bionic 桥接？

`dagu` 原厂 `vendor` 停留在 **Android 11 (VNDK 30 / HIDL)**，而 HyperOS 4（Android 17）的框架与系统服务大量改为直连 **AIDL HAL**。通过纯 C + `libbinder_ndk.so` + `libhidlbase.so`（手动维护 `BpHwBinder` / `BnHwBinder` ABI 与 `AIBinder` 事务编码），可在不升级整个 vendor（保持原厂相机/传感器/高通闭源栈 100% 稳定）的前提下，为 Android 17 补齐全部关键 AIDL 接口。

## 编译前置条件

1. Linux / WSL2 环境安装 `clang`、`lld`、`binutils-aarch64-linux-gnu`（提供 `aarch64-linux-gnu-strip` 与 `readelf`）。
2. 从 `dagu` 原厂底包（`OS2.0.10.0.ULZCNXM`）提取以下 64 位共享库放入 `./lib64/`（或通过 `SYSROOT_LIBS` 指定路径）：
   - `libbinder_ndk.so`、`libhidlbase.so`、`libutils.so`、`liblog.so`、`libc.so`、`libm.so`、`libdl.so`、`libc++.so`、`libbase.so`、`libcutils.so`、`libhardware.so`

## 编译命令

```bash
# 一键编译全部 29 个桥接并执行零 glibc / 零 __stack_chk ABI 门禁检查
SYSROOT_LIBS=/path/to/dagu_lib64 ./build_all.sh

# 编译单个桥接
SYSROOT_LIBS=/path/to/dagu_lib64 ./build_bridge.sh vendor.xiaomi.hardware.displayfeature_aidl-service.bridge src/displayfeature_bridge.c
```

输出产物默认位于 `./bin/`，部署到 `/vendor/bin/hw/`，配套 `init/*.rc` 放入 `/vendor/etc/init/`，`vintf/*.xml` 放入 `/vendor/etc/vintf/manifest/`，并按 `device_configs/selinux/` 中的 diff 补齐 SELinux 策略与上下文。

## 审计与验证

全部 29 个桥接均已完成反编译与真机审计（v33），详见 [`AUDIT_REPORT.md`](AUDIT_REPORT.md)。
