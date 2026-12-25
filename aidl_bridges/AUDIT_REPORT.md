# `dagu` HyperOS 4 AIDL 桥接全量反编译与稳定性审计报告

> **审计范围**：`/vendor/bin/hw/*.bridge` 全部 **29 个二进制（30 个 AIDL 接口）** + 公共底座 `hidl_client.c` / `bionic_bridge.h` + `dagu_aidl_bridges.rc` / VINTF Manifest / `vendor_service_contexts`。  
> **审计方法**：
> 1. **ABI 与部署核验**：对全部 29 个 ELF 进行 `readelf` 符号、解释器、`NEEDED` 检查及与 `bridge_sdk/bin/` 的字节级哈希比对；反汇编 VNDK 30 `libhidlbase.so` 逐一验证全部 C++ 内存偏移与 Vtable 布局。
> 2. **三方反编译交叉核验**：使用 `aarch64-linux-gnu-objdump`（全 PLT 解析）反汇编 OS4 官方 `-ndk.so`（17 个）与 `dagu` 底包 HIDL `.so` / `libboot_control_qti.so`（33 个），并用 `baksmali` 反编译 `miui-services.jar` / `PowerOffAlarm.apk` / `QcomSoterService.apk` / `vendor.qti.sla.service-V1-java.jar` / `MiTrustService.apk` / `PaymentService.apk` / `IFAAService.apk`（10 个 Java AIDL），以及直接反汇编无源码的 `soter.bridge` 与 `sla.bridge`。
> 3. **源码并发与内存安全审计**：逐行检查全部 27 份 `.c` 源码与公共头文件的线程安全、生命周期、越界、空指针、句柄/Binder 泄漏和重连逻辑。

---

## 一、总体结论

- **ABI & 链接卫生**：**29/29 全绿**（全部使用 `/system/bin/linker64`，0 glibc / `__errno_location` / `__stack_chk` 符号，与 `bridge_sdk/bin/` 100% 字节一致）。
- **VNDK 30 `libhidlbase.so` 底层偏移反汇编核验**：
  - `BHwBinder::RefBase` 子对象偏移 `+0x20` ✅（`_ZN7android8hardware9BHwBinderC1Ev` 实证）
  - `BHwBinder::onTransact` 位于主 vtable slot 11 (`+88`) ✅（`BHwBinder::transact` `ldr x8, [x8, #88]` 实证）
  - `libc++ std::function::__f_` 偏移 `+32` ✅（`BHwBinder::transact` `str x19, [sp, #32]` 实证）
  - `BpHwBinder::mHandle` 偏移 `+8` ✅（`BpHwBinder::C1Ei` `str w20, [x19, #8]` 实证）
  - `ProcessState::self()` 使用 AArch64 `x8` 间接返回 `sp<ProcessState>` ✅
  - `sizeof(android::hardware::Parcel) == 128` 字节 ✅（`Parcel::C1Ev` 初始化 `[0, 128)` 实证）
- **但反编译与并发审计发现了明确、可复现的真实缺陷**：
  - **P0（内存破坏 / UAF / 必现客户端异常）**：**5 项**
  - **P1（核心功能静默失效 / 协议错位 / 方法缺失）**：**7 项**
  - **P2（僵尸回调泄漏 / 锁内 IPC / 数据竞争 / 轻微不规范）**：**7 项**
  - **完全通过（协议 + 稳定性无缺陷）**：**15 个桥接服务**

---

## 二、P0 严重稳定性与崩溃风险（强烈建议优先修复）

### P0-1：`hidl_client.c` — 回调 `interfaceDescriptor` 确定性栈越界写破坏调用方栈帧
- **位置**：`bridge_sdk/src/hidl_client.c:244-255`
- **反汇编铁证**：`android::hardware::Parcel::Parcel()` 实测对象大小仅 **128 字节**，由 `libhidlbase.so` 在 `IPCThreadState::executeCommand` 栈上分配并传入 `onTransact(reply_p)`。而 `hidl_parcel_t` 大小为 **840 字节**（`opaque[256]` + `hdrs[24]` + `hdr_count@640` + `owned_bufs[24]` + `owned_count@836`）。
- **缺陷**：`hidl_cb_on_transact_trampoline` 直接将 `reply_p` 强转为 `hidl_parcel_t *reply`，并在 `code == 256136003u (interfaceDescriptor)` 时调用 `hidl_parcel_write_string(reply, ...)`：
  - 读取栈外偏移 `+640` / `+836` 处的未初始化垃圾数据；
  - 若垃圾值 `< 24`，直接向 `reply_p + 256..836` **越界写入调用方栈帧（覆盖返回地址/canary 导致 SIGSEGV）**，且 `malloc` 出的字符串永远泄漏；
  - 若垃圾值 `>= 24`，静默返回 `-ENOMEM`，`interfaceDescriptor` 返回残缺 Parcel。
- **影响范围**：所有注册了双向 HIDL 回调的桥接（`display_config`、`displayfeature`、`dolby_dms`、`keyboardnanoapp`、`misys`），只要底包 HIDL 服务端对回调调用 `interfaceDescriptor()` 就会触发。
- **修复**：在 `interfaceDescriptor` 分支中像 `interfaceChain` 一样使用局部栈 `hidl_vec_hdr_t` + 直接调 `hidl_parcel_write_buffer` / `hidl_parcel_write_embedded`（绝不对 `libhidlbase` 传入的 `reply_p` 调用访问 `hdrs`/`owned_bufs` 的辅助函数）。

### P0-2：`dolby_dms_bridge.c` — 回调注销存在无锁 Use-After-Free（SIGSEGV）+ 句柄永久泄漏与串台
- **位置**：`bridge_sdk/src/dolby_dms_bridge.c:25-46`、`227-263`
- **缺陷**：
  1. `dms_hidl_cb_on_transact` **完全不加 `g_cb_lock`** 就直接读 `slot->used`、`slot->aidl_cb` 并执行 `AIBinder_transact(slot->aidl_cb, ...)`；同时另一个 Binder 线程在 `unregisterCallback` 释放锁后立即 `AIBinder_decStrong(old_aidl)`，并发时直接触发 **Use-After-Free 崩溃**。
  2. 注销后 `g_cbs[i].hidl_cb` 未清空且从不释放；新客户端复用槽位 `i` 后，旧 `hidl_cb` 仍指向 `&g_cbs[i]`，造成回调串台与内存泄漏。
- **修复**：在 `dms_hidl_cb_on_transact` 中加锁拷贝 `aidl_cb` + `AIBinder_incStrong` + 拷贝 `event_id`，解锁后再 `transact` 并 `AIBinder_decStrong`（参照 `keyboardnanoapp_bridge.c` / `misys_aidl_bridge.c` 的安全模式）。

### P0-3：`power_aidl_service.c` — `IPowerHintSession::setThreads` 无锁 double-free / UAF + `calloc` 未判空
- **位置**：`bridge_sdk/src/power_aidl_service.c:75-86`、`147-149`、`168-170`
- **缺陷**：
  1. `case 7 (setThreads)` 在 4 线程 Binder 池下**无锁**执行 `if (s->tids) free(s->tids); s->tids = arr.data;`，同一 session 并发调用 `setThreads` 会导致 **double-free / UAF 崩溃**。
  2. `createHintSession` / `createHintSessionWithConfig` 中 `calloc(1, sizeof(*s))` 未检查 `NULL`，OOM 时直接空指针解引用；`g_next_sess_id++` 非原子自增存在数据竞争。
- **修复**：在 `hint_session_t` 中加 `pthread_mutex_t lock` 保护 `tids`/`num_tids`；判空 `calloc` 返回值；用 `__atomic_fetch_add(&g_next_sess_id, 1, __ATOMIC_RELAXED)`。

### P0-4：`citsensor_bridge.c` — `getSensorSn` 必现 `bad array lengths` 崩溃 + `getCalibrated` 返回类型错误 + Hash 不匹配
- **位置**：`bridge_sdk/src/citsensor_bridge.c:8`、`66-76`、`96-102`、`108-124`
- **反编译铁证（`miui-services.jar` -> `ICitSensorService$Stub$Proxy`）**：
  1. **`getSensorSn(int, char[])`**（`case 0x0e`）：Java 客户端在回复中调用 `v1.readCharArray(p2)`，Android `Parcel.readCharArray` 强制校验 `readInt() == p2.length`，否则直接抛出 `RuntimeException("bad array lengths")`。桥接写死了 `AParcel_writeInt32(out, 0)`，只要客户端传非空 `char[N]` 即必崩！
  2. **`getCalibrated()`**（`case 0x0b`）：官方返回 **`int`**（`readInt()`），而桥接调用 `aidl_write_str(out, cal)` 写出了一个 String！只是因 `"1"` 的长度恰好为 `1` 掩盖了错误；若路径不存在写出 `"calibrated"` 会错误返回 `10` 且残留脏字节。
  3. **`getConfig` / `setArrayConfig`**（`case 0x05` / `0x0d`）：直接调 `AParcel_writeFloatArray(out, arr.data, ...)`，若 `arr.data == NULL` 会写出 `-1`（null），与非空入参不匹配。
  4. **`HASH` 不匹配**：官方为 `c884103fd60c9579b3d5dd0ce575e87fd32aeb4e`，桥接写成了 `3ee39703d06a3273194e28703d44696525992811`。
- **修复**：`getCalibrated` 改为 `AParcel_writeInt32(out, exists ? 1 : 0)`；`getSensorSn` 按入参 `len` 写回等长零填充 `char16` 数组（`len < 0` 写 `-1`）；更新 `I_HASH`；`float[]` 使用 non-null 保护。

### P0-5：`servicetracker_bridge.c` — `getServiceBCount` 传入非空数组必抛 `RuntimeException("bad array lengths")`
- **位置**：`bridge_sdk/src/servicetracker_bridge.c:130-135`
- **反编译铁证（`miui-services.jar` -> `IServicetracker$Stub$Proxy.getServiceBCount`）**：客户端先写 `arr.length`，回复中读 `readInt()` 后调用 `v1.readTypedArray(p1, ServiceRecord.CREATOR)`。`Parcel.readTypedArray` 要求回复数组长度与 `p1.length` 严格一致，否则直接抛 `RuntimeException("bad array lengths")` 崩溃！桥接固定写 `0`。
- **修复**：当 `arr_sz > 0` 时写出 `arr_sz` 后循环写 `arr_sz` 个 `0`（null 元素），`arr_sz < 0` 时写 `-1`（并对 `arr_sz` 设合理上限如 4096）。

---

## 三、P1 功能失效与协议错位（实锤缺陷）

### P1-1：`power_aidl_service.c` & `uniperf_aidl_bridge.c` — `perf@2.0::IPerf::perfHint` 第 5 参数写错导致提频全部被拒收
- **位置**：`power_aidl_service.c:30`、`uniperf_aidl_bridge.c:66`
- **反编译铁证（`base/vendor_a/lib64/vendor.qti.hardware.perf@2.0.so` -> `BpHwPerf::_hidl_perfHint`）**：
  - 签名：`perfHint(uint32_t hint, hidl_string userDataStr, int32_t userData1, int32_t userData2, hidl_vec<int32_t> reserved)`
  - 线上格式：第 5 个参数必须是 `writeBuffer(hidl_vec_hdr)` + `writeEmbeddedBuffer`（`hidl_parcel_write_vec`）。
  - 两个桥接都错写成了 `hidl_parcel_write_i32(&req, 0)`！导致底包 `perf@2.2-service` 解析 `readBuffer` 失败并拒收所有来自 Power HAL（`setMode` / `setBoost` / `sendHint`）和 Uniperf（`perfHintAsync` / `perfHintUpdate`）的提频请求！
- **修复**：改为 `hidl_parcel_write_vec(&req, NULL, 0, sizeof(int32_t))`（`uniperf` 传入 `reserved.data, reserved.len`）。

### P1-2：`boot_aidl_bridge.c` — `setSnapshotMergeStatus` 对 `libboot_control_qti.so` 返回值判断完全取反
- **位置**：`bridge_sdk/src/boot_aidl_bridge.c:212-219`
- **反编译铁证（`base/vendor_a/lib64/libboot_control_qti.so` -> `_Z25set_snapshot_merge_status...`）**：
  - 汇编末尾 `and w0, w20, #0x1; ret` —— 返回 **`bool`**（**`1` = 成功，`0` = 失败**）！
  - 桥接判断 `if (rc == 0)` 为成功，**导致成功被判成 `COMMAND_FAILED (101)`，失败反而被判成 OK**！
- **修复**：改为 `bool ok = p_set_merge_status ? (p_set_merge_status(st) != 0) : true;`。

### P1-3：`dumpstate_aidl_bridge.c` — `dumpstateBoard` 多读一个 `nonnull` int32 导致 FD 读取错位失败
- **位置**：`bridge_sdk/src/dumpstate_aidl_bridge.c:48-61`
- **反编译铁证（`android.hardware.dumpstate-V1-ndk.so` -> `BpDumpstateDevice::dumpstateBoard` + element writer `0x634c`）**：
  - `AParcel_writeParcelableArray` 回调直接尾调用 `AParcel_writeParcelFileDescriptor(parcel, fd)`，**不在前面额外写 `nonnull` int32**（`AParcel_writeParcelFileDescriptor` 内部已包含 header）。
  - 桥接额外多调了一次 `AParcel_readInt32(in, &nonnull)`，直接破坏后续 `AParcel_readParcelFileDescriptor` 和 `mode`/`timeoutMillis` 的读取位置。
- **修复**：去掉外层 `nonnull` 读取，循环 `count` 次直接调用 `AParcel_readParcelFileDescriptor(in, &fd)`。

### P1-4：`health_aidl_service.c` — `BatteryHealthData::batteryStateOfHealth` 错写为 `int32`（官方 V2/V5 均为 `int64`）
- **位置**：`bridge_sdk/src/health_aidl_service.c:40-51`
- **反编译铁证（`android.hardware.health-V2-ndk.so` & `V5-ndk.so` -> `BatteryHealthData::readFromParcel`）**：
  - V2 仅含 3 个 `int64`：`batteryManufacturingDateSeconds`、`batteryFirstUsageSeconds`、`batteryStateOfHealth`（全为 `AParcel_readInt64`）。
  - 桥接把第 3 个字段写成了 `AParcel_writeInt32(out, soh)`，仅因后面紧跟的 `AParcel_writeString(out, "", 0)` 恰好写入 4 字节 `0` 才在小端下凑巧组成了高 32 位为 0 的 `soh`，但后续字段完全错位。
- **修复**：改为 `AParcel_writeInt64(out, (int64_t)soh);`（V2 仅写这 3 个 `int64` 即可，或补写正确的 `string("")` + `int32(0)`）。

### P1-5：`display_config_bridge.c` — `setQsyncMode` 事务号错位（`0x26` vs `0x27`）且 `default:` 破坏未实现带返回值方法
- **位置**：`bridge_sdk/src/display_config_bridge.c:140`、`200`、`326`、`72-86`
- **反编译铁证（`vendor.qti.hardware.display.config-V18-ndk.so`）**：
  1. `0x26 (38)` 是 **`setCWBOutputBuffer`**，`0x27 (39)` 才是 **`setQsyncMode`**！桥接把 `setQsyncMode` 错放到了 `case 0x26`。
  2. `default: return aidl_write_ok(out);` 对所有未实现的带返回值方法（如 `0x28..0x37` 中的 `isSmartPanelConfig`、`getDisplayHwId`、`getSupportedDisplayRefreshRates`、`registerCallback` 等）只写 `EX_NONE` 不写返回值，会导致客户端 `STATUS_NOT_ENOUGH_DATA`。
  3. `dc_perform` 在 `composer` 重启后，若 `hidl_transact` 内部已自动重连了新 `composer` 句柄，旧 `g_client_handle` 不会收到 `DEAD_OBJECT` 而只返回业务错误码，导致 `g_client_handle` 永不刷新、后续调用永久失败。
  4. `Attributes` 多写了第 8 个 `int32(0)`，`HDRCapsParams` 多写了第 3 个 `float(0.5f)` 且丢弃了 `dc_perform(0x0e)` 真实返回值（缺少 Dolby Vision `type=1`）。
- **修复**：修正 `setQsyncMode` 到 `case 0x27`；`default:` 改为 `aidl_write_ex(out, EX_UNSUPPORTED_OPERATION)`（并对高频查询补合理返回值）；`dc_perform` 在 `err != 0` 且句柄可能失效时重新 `registerClient` 一次；精简 `Attributes` 和 `HDRCapsParams` 多余字段。

### P1-6：`vendor.qti.hardware.soter-service.bridge`（无源码二进制）— 缺失 4 个合法 `ISoter` 方法
- **反汇编铁证（`soter.bridge` + `QcomSoterService.apk` + `soter@1.0.so`）**：
  - 官方 `ISoter` 共有 14 个方法（`0x01..0x0e`），均在 `dagu` `soter@1.0.so` 中有完整对应实现。
  - 当前二进制仅实现了 10 个，漏掉了 **`0x02 (exportAttkPublicKey -> HIDL #3)`**、**`0x06 (generateAttkKeyPair -> HIDL #1)`**、**`0x08 (getDeviceId -> HIDL #4)`**、**`0x0e (verifyAttkKeyPair -> HIDL #2)`**，直接返回 `EX_UNSUPPORTED_OPERATION`，会影响微信指纹/Soter ATTK 校验与设备 ID 获取！
  - 此外 `initSign` 读第 2 个字符串失败路径未释放第 1 个字符串。
- **修复**：在 `bridge_sdk/src/` 补建规范源码 `soter_aidl_bridge.c`（以及 `sla_aidl_bridge.c`），补齐全部 14 个方法并统一接入 `hidl_client.c`。

### P1-7：`uniperf_aidl_bridge.c` — 9 个 `ONEWAY` 方法错误写入回复 Parcel
- **位置**：`bridge_sdk/src/uniperf_aidl_bridge.c:21-89`、`134-138`
- **反编译铁证（`vendor.xiaomi.hardware.uniperf-V1-ndk.so`）**：`0x01..0x05`、`0x0d..0x10` 全部带 `FLAG_ONEWAY (fl=1)`。桥接全部返回 `aidl_write_ok(out)`，建议统一改为 `return STATUS_OK;`。

---

## 四、P2 稳定性加固与细节隐患

1. **`thermal_aidl_service.c` 僵尸回调泄漏（16 槽耗尽风险）**：`notify_one_cb()` 未检查 `AIBinder_transact == STATUS_DEAD_OBJECT` 并释放死亡回调，进程重启累计 16 次后无法再注册新温控回调。另 `thermal_poll_thread` / `health_aidl_service.c` / `displayfeature_bridge.c` 均存在**持互斥锁执行跨进程 `AIBinder_transact`**，建议改为锁内拷贝+`incStrong`、锁外 `transact`+`decStrong`。
2. **`bionic_bridge.h` 中 `bridge_cb_associate` 无锁 TOCTOU 竞态**：多线程并发首次调用会重复 `AIBinder_Class_define` 并覆盖 `*cls_slot`。应加锁或在 `main()` 中预先初始化所有回调 `AIBinder_Class*`。
3. **`displayfeature_bridge.c` 底包重启后回调失联**：`registerCallback` 仅在 `first_reg`（`!g_hidl_cb`）时向 HIDL 注册；若 `displayfeature@1.0-service` 重启，桥接不会重新注册 HIDL 回调。
4. **`hidl_client.c` `hidl_invalidate` 泄漏 `BpHwBinder` 强引用**：清空 `svc->sp_binder = NULL` 前未调用 `RefBase::decStrong`（仅在底包 HIDL 频繁重启时微量泄漏）。
5. **`tidaservice_bridge.c` Hash 不一致**：`PaymentService.apk` 中 `ITidaService.HASH = "notfrozen"`，桥接写的是 `"5730c3ffe661972558ad632c7d2aa7bbe9126bab"`（若客户端做 strict hash 校验会报错）。
6. **`misys_aidl_bridge.c` 细节**：`case 3 (MiSysReadFile)` 优先走 `sysfs_read_str` 会裁掉文件末尾换行且限长 `4096 B`；`case 0x11/0x12` 对 `asz`/`fsz` 建议增加上限校验（如 `<= 64 MiB`）防异常参数触发大 `mmap`。
7. **`soter` / `sla` 源码缺失归档**：目前 `bridge_sdk/src/` 缺少这两个二进制的 `.c` 源码（共 27 份源码 vs 29 个二进制），不利于长期维护与统一修复。

---

## 五、全部 29 个桥接服务（30 个接口）逐项验证总表

| # | 桥接服务 | AIDL 接口 / 版本 | 反编译真值来源 | 协议核验 | 稳定性核验 | 状态 |
| :-: | --- | --- | --- | :---: | :---: | --- |
| 1 | `hidl_client.c` / `bionic_bridge.h` | 公共底座 | VNDK30 `libhidlbase.so` | 偏移全对 | **P0-1 栈越界**、P2-2、P2-4 | **需修复 (P0)** |
| 2 | `boot-service.bridge` | `IBootControl` V1 | `boot-V1-ndk.so` + `libboot_control_qti.so` | **P1-2 merge 返回值取反** | 良好 | **需修复 (P1)** |
| 3 | `dumpstate-service.bridge` | `IDumpstateDevice` V1 | `dumpstate-V1-ndk.so` | **P1-3 FD 多读 nonnull** | 良好 | **需修复 (P1)** |
| 4 | `health-service.bridge` | `IHealth` V2 | `health-V2/V5-ndk.so` | **P1-4 SOH 错写 int32** | P2-1 锁内 IPC/未去重 | **需修复 (P1)** |
| 5 | `memtrack-service.bridge` | `IMemtrack` V1 | `memtrack-V1-ndk.so` | ✅ 全对 | ✅ 良好 | **通过** |
| 6 | `power-service.bridge` | `IPower` V5 + `Session` | `power-V7-ndk.so` + `perf@2.0.so` | **P1-1 perfHint 第5参错** | **P0-3 setThreads UAF** | **需修复 (P0/P1)** |
| 7 | `thermal-service.bridge` | `IThermal` V3 | `thermal-V3-ndk.so` | ✅ 全对 | P2-1 僵尸回调泄漏 | **建议加固 (P2)** |
| 8 | `dolby.dms-service.bridge` | `IDms` V1 + `Callbacks` | `dms@2.0.so` | ✅ HIDL 映射对 | **P0-2 回调 UAF + 泄漏** | **需修复 (P0)** |
| 9 | `qti.alarm-service.bridge` | `IAlarm` V1 | `PowerOffAlarm.apk` + `alarm@1.0.so` | ✅ 4/4 全对 | ✅ 良好 | **通过** |
| 10 | `display.config-service.bridge` | `IDisplayConfig` V12 | `display.config-V18-ndk.so` + `@2.0.so` | **P1-5 0x26/0x27错位+default** | P1-5 重连句柄失效 | **需修复 (P1)** |
| 11 | `perf2-service.bridge` | `IPerf` V1 | `perf2-V1-ndk.so` + `perf@2.0/2.2.so` | ✅ 17/17 全对 | ✅ 良好 | **通过** |
| 12 | `sensorscalibrate-service.bridge` | `ISensorsCalibrate` V1 | `sensorscalibrate@1.0.so` | ✅ 全对 | ✅ 良好 | **通过** |
| 13 | `servicetrackeraidl-service.bridge` | `IServicetracker` V1 | `miui-services.jar` + `@1.0..1.2.so` | **P0-5 case 0x07 数组崩溃** | ✅ 良好 | **需修复 (P0)** |
| 14 | `soter-service.bridge` | `ISoter` V1 | `QcomSoterService.apk` + `soter@1.0.so` | **P1-6 缺失 4 个方法** | 无源码归档 + 异常路径漏 free | **需修复 (P1)** |
| 15 | `qccvndhal_aidl-service.bridge` | `IQccvndhal` V2 | `qccvndhal_aidl-V2-ndk.so` + `@1.0.so` | ✅ 7/7 全对 | ✅ 良好 | **通过** |
| 16 | `sla.service-service.bridge` | `ISlaAIDLService` V1 | `sla.service-V1-java.jar` + `@1.0.so` | ✅ 16/16 全对 | 缺源码归档 | **通过 (P2 归档)** |
| 17 | `midevauth-service.bridge` | `IMidevauthService` V1 | `midevauth@1.0.so`（真机已验） | ✅ 17/17 对齐 | ✅ 良好 | **通过** |
| 18 | `mtdservice-service.bridge` | `IMTService` V1 | `MiTrustService.apk` + `@1.0..1.3.so` | ✅ 30/30 + `MTServiceResult` 全对 | ✅ 良好 | **通过** |
| 19 | `tidaservice-service.bridge` | `ITidaService` V1 | `PaymentService.apk` + `@1.0/1.2.so` | 7/7 对齐，P2-5 Hash 不同 | ✅ 良好 | **基本通过 (P2)** |
| 20 | `blackbox-service.bridge` | `IBlackboxImpl` V1 | `blackbox-V1-ndk.so` | ✅ 9/9 全对 | ✅ 良好 | **通过** |
| 21 | `mihwcextension-service.bridge` | `IMiHwcExtension` V3 | `mihwcextension-V3-ndk.so` | ✅ 11/11 全对 | ✅ 良好 | **通过** |
| 22 | `displayfeature_aidl-service.bridge` | `IDisplayFeature` V2 | `displayfeature_aidl-V2-ndk.so` + `@1.0` | ✅ 10/10 全对 | P2-1 锁内 IPC / P2-3 重连 | **建议加固 (P2)** |
| 23 | `keyboardnanoapp_aidl-service.bridge` | `IKeyboardNanoapp_aidl` V1 | `miui-services.jar` + `@1.0.so` | ✅ 双向回调全对 | ✅ 锁外 IPC 写法规范 | **通过** |
| 24 | `mfidoca-service.bridge` | `IFidoService` V1 | `mfidoca@1.0.so` | ✅ 5/5 全对 | ✅ 良好 | **通过** |
| 25 | `micharge-service.bridge` | `IMiCharge` V2 | `micharge-V2-ndk.so` + `@1.0.so` | ✅ **56/56 全对** | ✅ 良好 | **通过** |
| 26 | `misys-service.bridge` | `IMiSysCore` V1 + `IMiSysImpl` V3 | `misys.core/common-ndk.so` + `@1..4` | ✅ 2+22 + `Ashmem`/`FileInfo` 全对 | P2-6 细节可加固 | **通过 (P2)** |
| 27 | `mlipay-service.bridge` | `IMlipayService` V1 | `IFAAService.apk` + `@1.0/1.1.so` | ✅ 6/6 全对 | ✅ 良好 | **通过** |
| 28 | `uniperf-service.bridge` | `IUniperf` V1 | `uniperf-V1-ndk.so` + `perf@2.0.so` | **P1-1 perfHint错 + P1-7 ONEWAY** | ✅ 良好 | **需修复 (P1)** |
| 29 | `touchfeature-service.bridge` | `ITouchFeature` V1 | `touchfeature-V1-ndk.so` + `@1.0.so` | ✅ 14/14 全对 | ✅ 良好 | **通过** |
| 30 | `citsensorservice-service.bridge` | `ICitSensorService` V1 | `miui-services.jar` + `@1.0/1.1.so` | **P0-4 多处错位+崩溃** | ✅ 良好 | **需修复 (P0)** |
