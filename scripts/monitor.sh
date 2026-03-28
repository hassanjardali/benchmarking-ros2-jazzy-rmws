#!/usr/bin/env bash
# Live dashboard: transport mode, CPU, SHM, latency, topic bandwidth, NVMe
# Usage: ./monitor.sh [interval_seconds]   (default: 3)

INTERVAL="${1:-3}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROBE="${SCRIPT_DIR}/monitor_probe.py"

RMW_NAME="${RMW_IMPLEMENTATION:-not_set}"
SAFE_RMW_NAME=$(printf "%s" "$RMW_NAME" | tr '/:' '__' | tr -c '[:alnum:]_.-' '_')
LOG_FILE="monitor_${SAFE_RMW_NAME}.txt"

R="\033[91m"; Y="\033[93m"; G="\033[92m"; C="\033[96m"; B="\033[1m"; X="\033[0m"

color_pct() {
    local v=$1
    if   awk "BEGIN{exit !($v > 85)}"; then printf "%b%s%%%b" "$R" "$v" "$X"
    elif awk "BEGIN{exit !($v > 60)}"; then printf "%b%s%%%b" "$Y" "$v" "$X"
    else printf "%b%s%%%b" "$G" "$v" "$X"; fi
}

color_lat() {
    local v=$1
    if   awk "BEGIN{exit !($v > 1000)}"; then printf "%b%s us%b" "$R" "$v" "$X"
    elif awk "BEGIN{exit !($v > 200)}";  then printf "%b%s us%b" "$Y" "$v" "$X"
    else printf "%b%s us%b" "$G" "$v" "$X"; fi
}

print_mode() {
    local prof="${FASTRTPS_DEFAULT_PROFILES_FILE:-none}"
    local cyc="${CYCLONEDDS_URI:-none}"
    if [[ "${RMW_IMPLEMENTATION:-}" == *"cyclonedds"* ]]; then
        if [[ "$cyc" == *"shm"* ]]; then
            printf "%bCycloneDDS SHM%b  (iceoryx, config: %s)\n" "$G" "$X" "$cyc"
        else
            printf "%bCycloneDDS DEFAULT%b (UDP, config: %s)\n" "$Y" "$X" "$cyc"
        fi
    elif [[ "$prof" == *"shm"* ]]; then
        printf "%bFastDDS SHM%b  (profile: %s)\n" "$G" "$X" "$prof"
    elif [[ "${RMW_IMPLEMENTATION:-}" == *"fastrtps"* ]]; then
        printf "%bFastDDS DEFAULT%b (UDP loopback)\n" "$Y" "$X"
    else
        printf "%s\n" "${RMW_IMPLEMENTATION:-not set}"
    fi
}

# Fill PROBE_ORDER, LAT_*, BW_* from one Python run (stdin: ros2 topic list -t subset)
load_probe_results() {
    local probe_out=$1
    PROBE_ORDER=()
    unset LAT_AVG LAT_MIN LAT_MAX LAT_N BW_MIB BW_HZ
    declare -gA LAT_AVG LAT_MIN LAT_MAX LAT_N BW_MIB BW_HZ

    local k topic a b c d
    while IFS=$'\t' read -r k topic a b c d; do
        [[ -z "$k" ]] && continue
        case $k in
            lat)
                PROBE_ORDER+=("$topic")
                if [[ "$a" == "no_data" ]]; then
                    LAT_AVG[$topic]=""
                else
                    LAT_AVG[$topic]=$a; LAT_MIN[$topic]=$b; LAT_MAX[$topic]=$c; LAT_N[$topic]=$d
                fi
                ;;
            bw)
                if [[ "$a" == "no_data" ]]; then
                    BW_MIB[$topic]=""; BW_HZ[$topic]=""
                else
                    BW_MIB[$topic]=$a; BW_HZ[$topic]=$b
                fi
                ;;
        esac
    done <<< "$probe_out"
}

NVME_DEV=
while read -r name _; do
    case $name in nvme*) NVME_DEV=$name; break ;; esac
done < <(lsblk -d -no NAME 2>/dev/null || true)

nvme_prev=0
[[ -n "$NVME_DEV" ]] && nvme_prev=$(awk '{print $7}' "/sys/block/${NVME_DEV}/stat" 2>/dev/null || echo 0)
TIME_PREV=$SECONDS

printf "Logging monitor output to: %s\n" "$LOG_FILE"
exec > >(tee -a "$LOG_FILE") 2>&1

while true; do
    clear
    printf "%b=== ROS 2 Transport Monitor  [%s]  interval=${INTERVAL}s ===%b\n" "$B" "$(date +%H:%M:%S)" "$X"

    printf "\n%bTRANSPORT MODE%b\n  " "$C" "$X"
    print_mode

    printf "\n%bCPU PER CORE%b\n" "$C" "$X"
    while read -r core used; do
        printf "  Core %-3s  " "$core"
        color_pct "$used"
        printf "\n"
    done < <(mpstat -P ALL 1 1 2>/dev/null | awk '/^[0-9]/ && $3~/^[0-9]+$/ {printf "%s %.1f\n", $3, 100-$NF}')

    printf "\n%bSHARED MEMORY SEGMENTS%b\n" "$C" "$X"
    read -r shm_count shm_mb < <(ipcs -m 2>/dev/null | awk 'BEGIN{c=0;s=0} !/^--|key|^Shared|^$/ {c++; s+=$5} END {printf "%d %.0f", c, s/1048576}')
    printf "  Segments: %s   Total: %s MB\n" "${shm_count:-0}" "${shm_mb:-0}"

    if [[ "${FASTRTPS_DEFAULT_PROFILES_FILE:-}" == *"shm"* ]] || [[ "${CYCLONEDDS_URI:-}" == *"shm"* ]]; then
        printf "\n%bSHM FILES (/dev/shm)%b\n" "$C" "$X"
        if found=$(ls -lh /dev/shm/ 2>/dev/null | grep -iE 'fast|dds|rtps|iox|iceoryx|roudi' || true) && [[ -n "$found" ]]; then
            awk '{printf "  %-10s  %s\n", $5, $9}' <<< "$found"
        else
            printf "  (none - start your nodes)\n"
        fi
    fi

    printf "\n%bLATENCY  (header.stamp age at subscriber receive)%b\n" "$C" "$X"
    printf "  %bgreen < 200us   yellow < 1ms   red >= 1ms%b\n" "$Y" "$X"
    printf "  %-38s  %9s  %9s  %9s  %s\n" "topic" "avg" "min" "max" "n"

    topics_block=$(ros2 topic list -t 2>/dev/null | grep -E 'image_raw|points' || true)
    probe_out=""
    if [[ -n "$topics_block" ]]; then
        probe_out=$(printf '%s\n' "$topics_block" | python3 "$PROBE" || true)
    fi
    load_probe_results "$probe_out"

    for topic in "${PROBE_ORDER[@]}"; do
        if [[ -z "${LAT_AVG[$topic]:-}" ]]; then
            printf "  %-38s  (no msgs in 2s)\n" "$topic"
        else
            printf "  %-38s  " "$topic"
            color_lat "${LAT_AVG[$topic]}"; printf "  "
            color_lat "${LAT_MIN[$topic]}";  printf "  "
            color_lat "${LAT_MAX[$topic]}";  printf "  n=%s\n" "${LAT_N[$topic]}"
        fi
    done

    if [[ ${#PROBE_ORDER[@]} -eq 0 ]]; then
        if [[ -z "$topics_block" ]]; then
            printf "  (no camera/lidar topics — publisher running? same RMW? try: ros2 topic list)\n"
        else
            printf "  (topics listed but probe returned nothing — check %s)\n" "$PROBE"
        fi
    fi

    printf "\n%bTOPIC BANDWIDTH%b\n" "$C" "$X"

    for topic in "${PROBE_ORDER[@]}"; do
        mib="${BW_MIB[$topic]:-}"
        hz="${BW_HZ[$topic]:-}"
        if [[ -n "$mib" ]]; then
            printf "  %-38s  %s MiB/s %s Hz\n" "$topic" "$mib" "$hz"
        else
            printf "  %-38s  (no bw data)\n" "$topic"
        fi
    done

    if [[ -n "$NVME_DEV" ]]; then
        printf "\n%bNVME WRITE BANDWIDTH%b\n" "$C" "$X"
        nvme_now=$(awk '{print $7}' "/sys/block/${NVME_DEV}/stat" 2>/dev/null || echo 0)
        dt=$(( SECONDS - TIME_PREV )); [[ $dt -eq 0 ]] && dt=1
        bw=$(awk -v n="$nvme_now" -v p="$nvme_prev" -v d="$dt" 'BEGIN {printf "%.1f", (n - p) * 512 / 1048576 / d}')
        printf "  /dev/%s:  %s MB/s write\n" "$NVME_DEV" "$bw"
        nvme_prev=$nvme_now
        TIME_PREV=$SECONDS
    fi

    printf "\n%bCtrl+C to exit%b\n" "$B" "$X"
    sleep "$INTERVAL"
done
