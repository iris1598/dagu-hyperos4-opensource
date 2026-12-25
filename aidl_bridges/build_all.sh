#!/usr/bin/env bash
set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

declare -A TARGETS=(
  ["android.hardware.boot-service.bridge"]="boot_aidl_bridge.c"
  ["android.hardware.dumpstate-service.bridge"]="dumpstate_aidl_bridge.c"
  ["android.hardware.health-service.bridge"]="health_aidl_service.c"
  ["android.hardware.memtrack-service.bridge"]="memtrack_aidl_bridge.c"
  ["android.hardware.power-service.bridge"]="power_aidl_service.c"
  ["android.hardware.thermal-service.bridge"]="thermal_aidl_service.c"
  ["vendor.dolby.dms-service.bridge"]="dolby_dms_bridge.c"
  ["vendor.qti.hardware.alarm-service.bridge"]="qti_alarm_service.c"
  ["vendor.qti.hardware.display.config-service.bridge"]="display_config_bridge.c"
  ["vendor.qti.hardware.perf2-service.bridge"]="perf2_aidl_bridge.c"
  ["vendor.qti.hardware.sensorscalibrate-service.bridge"]="sensorscalibrate_bridge.c"
  ["vendor.qti.hardware.servicetrackeraidl-service.bridge"]="servicetracker_bridge.c"
  ["vendor.qti.hardware.soter-service.bridge"]="soter_aidl_bridge.c"
  ["vendor.qti.qccvndhal_aidl-service.bridge"]="qccvndhal_bridge.c"
  ["vendor.qti.sla.service-service.bridge"]="sla_aidl_bridge.c"
  ["vendor.xiaomi.hardware.aidl.midevauth-service.bridge"]="midevauth_bridge.c"
  ["vendor.xiaomi.hardware.aidl.mtdservice-service.bridge"]="mtdservice_bridge.c"
  ["vendor.xiaomi.hardware.aidl.tidaservice-service.bridge"]="tidaservice_bridge.c"
  ["vendor.xiaomi.hardware.blackbox-service.bridge"]="blackbox_aidl_service.c"
  ["vendor.xiaomi.hardware.display.mihwcextension-service.bridge"]="mihwcextension_service.c"
  ["vendor.xiaomi.hardware.displayfeature_aidl-service.bridge"]="displayfeature_bridge.c"
  ["vendor.xiaomi.hardware.keyboardnanoapp_aidl-service.bridge"]="keyboardnanoapp_bridge.c"
  ["vendor.xiaomi.hardware.mfidoca-service.bridge"]="mfidoca_bridge.c"
  ["vendor.xiaomi.hardware.micharge-service.bridge"]="micharge_service_v2.c"
  ["vendor.xiaomi.hardware.misys-service.bridge"]="misys_aidl_bridge.c"
  ["vendor.xiaomi.hardware.mlipay-service.bridge"]="mlipay_bridge.c"
  ["vendor.xiaomi.hardware.uniperf-service.bridge"]="uniperf_aidl_bridge.c"
  ["vendor.xiaomi.hw.touchfeature-service.bridge"]="touchfeature_bridge.c"
  ["vendor.xiaomi.sensor.citsensorservice-service.bridge"]="citsensor_bridge.c"
)

count=0
for bin in $(printf '%s\n' "${!TARGETS[@]}" | sort); do
  "$SCRIPT_DIR/build_bridge.sh" "$bin" "$SCRIPT_DIR/src/${TARGETS[$bin]}"
  count=$((count + 1))
done
echo "=== Built and ABI-verified $count / 29 AIDL bridges ==="
