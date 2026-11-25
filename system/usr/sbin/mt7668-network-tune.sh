#!/bin/sh
# ==============================================================================
# MediaTek MT7668 Wi-Fi TCP MSS Clamping & Network Tuning Service Helper
# Mitigates MTU 1408 Black Hole on IPv4 (iptables) and IPv6 (ip6tables).
# ==============================================================================

get_mt7668_interfaces() {
    ifaces=""
    for dev in /sys/class/net/*; do
        [ -d "$dev" ] || continue
        iface=$(basename "$dev")
        if [ -d "$dev/wireless" ] || [ -d "$dev/phy80211" ]; then
            drv=$(readlink -f "$dev/device/driver" 2>/dev/null || true)
            case "$drv" in
                *mt7668*|*wlan_mt7668*)
                    ifaces="$ifaces $iface"
                    ;;
            esac
        fi
    done
    # Fallback to wlan0 if module is loaded and wlan0 exists
    if [ -z "$ifaces" ] && [ -d "/sys/module/wlan_mt7668" ] && [ -d "/sys/class/net/wlan0" ]; then
        ifaces="wlan0"
    fi
    echo "$ifaces"
}

apply_tcpmss_rules() {
    cmd="$1"
    action="$2"
    iface="$3"
    command -v "$cmd" >/dev/null 2>&1 || return 0

    for chain_dir in "POSTROUTING -o" "OUTPUT -o" "FORWARD -o" "FORWARD -i"; do
        chain="${chain_dir%% *}"
        dir="${chain_dir##* }"
        if [ "$action" = "add" ]; then
            "$cmd" -t mangle -C "$chain" -p tcp --tcp-flags SYN,RST SYN "$dir" "$iface" -j TCPMSS --clamp-mss-to-pmtu 2>/dev/null || \
            "$cmd" -t mangle -A "$chain" -p tcp --tcp-flags SYN,RST SYN "$dir" "$iface" -j TCPMSS --clamp-mss-to-pmtu 2>/dev/null || true
        else
            while "$cmd" -t mangle -D "$chain" -p tcp --tcp-flags SYN,RST SYN "$dir" "$iface" -j TCPMSS --clamp-mss-to-pmtu 2>/dev/null; do :; done
        fi
    done
}

case "${1:-start}" in
    start)
        sysctl -w net.ipv4.tcp_mtu_probing=2 >/dev/null 2>&1 || true
        sysctl -w net.ipv4.tcp_slow_start_after_idle=0 >/dev/null 2>&1 || true
        for iface in $(get_mt7668_interfaces); do
            apply_tcpmss_rules iptables add "$iface"
            apply_tcpmss_rules ip6tables add "$iface"
        done
        ;;
    stop)
        for iface in $(get_mt7668_interfaces); do
            apply_tcpmss_rules iptables del "$iface"
            apply_tcpmss_rules ip6tables del "$iface"
        done
        ;;
    *)
        echo "Usage: $0 {start|stop}"
        exit 1
        ;;
esac
exit 0
