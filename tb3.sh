#!/usr/bin/env bash
# tb3.sh - start TurtleBot3 Burger SLAM or navigation with one command.
#
# Usage:
#   ./tb3.sh slam   # hotspot + clock sync + bringup + slam_toolbox + RViz + teleop
#   ./tb3.sh save   # save the map to $MAP (.yaml + .pgm)
#   ./tb3.sh nav    # hotspot + clock sync + bringup + Nav2 with the saved map
#   ./tb3.sh stop   # stop everything (laptop and robot)

# ---------- Settings: change these to match your setup ----------
PI_USER="pi"                        # the user you log in to the Pi with
PI_IP=""                            # leave empty to find the Pi automatically
LDS_MODEL="LDS-01"                  # or LDS-02
DOMAIN_ID=30
MAP="$HOME/map"                     # map is saved as map.yaml + map.pgm
SLAM_PARAMS="$HOME/slam_params.yaml"  # used if it exists
RVIZ_CONFIG="$HOME/slam.rviz"         # used if it exists
NAV_PARAMS="$HOME/my_burger_nav2.yaml"    # used if it exists
IFACE="wlp0s20f3"                   # laptop Wi-Fi card running the hotspot
HOTSPOT="Hotspot"                   # NetworkManager connection name for TB3-net
# ----------------------------------------------------------------

ROS_ENV="source /opt/ros/jazzy/setup.bash; export TURTLEBOT3_MODEL=burger ROS_DOMAIN_ID=$DOMAIN_ID"
eval "$ROS_ENV"

say() { echo -e "\e[1;32m[tb3]\e[0m $*"; }
die() { echo -e "\e[1;31m[tb3]\e[0m $*" >&2; exit 1; }

# Open a new terminal window that runs a command and stays open afterwards.
open_term() {
    local title="$1" cmd="$2"
    gnome-terminal --title="$title" -- bash -c "$cmd; echo; echo '[finished - press Enter to close]'; read" \
        || die "Could not open gnome-terminal."
}

start_hotspot() {
    if nmcli -t -f NAME connection show --active | grep -qx "$HOTSPOT"; then
        say "Hotspot is already on."
    else
        say "Turning on hotspot '$HOTSPOT'..."
        nmcli connection up "$HOTSPOT" >/dev/null || die "Could not turn on the hotspot."
    fi
}

find_pi() {
    if [ -n "$PI_IP" ]; then echo "$PI_IP"; return; fi
    # Ping the whole hotspot subnet so the Pi shows up in the neighbour table,
    # then pick the device with a Raspberry Pi MAC address.
    for i in $(seq 2 254); do ping -c1 -W1 "10.42.0.$i" >/dev/null 2>&1 & done
    wait
    ip neigh show dev "$IFACE" \
        | awk 'tolower($0) ~ /b8:27:eb|dc:a6:32|e4:5f:01|d8:3a:dd|2c:cf:67|28:cd:c1/ && !/FAILED/ {print $1; exit}'
}

wait_for_pi() {
    say "Looking for the Pi on the hotspot (up to 2 minutes)..."
    for _ in $(seq 1 12); do
        PI_IP_FOUND=$(find_pi)
        if [ -n "$PI_IP_FOUND" ]; then
            say "Found the Pi at $PI_IP_FOUND"
            return
        fi
        sleep 10
    done
    die "No Pi found. Is it on, and does it have TB3-net saved?"
}

sync_clock() {
    # If the Pi already syncs its clock from the laptop (chrony/timesyncd), wait for that.
    for _ in $(seq 1 10); do
        synced=$(ssh -o ConnectTimeout=5 "$PI_USER@$PI_IP_FOUND" \
            "timedatectl show -p NTPSynchronized --value" 2>/dev/null)
        if [ "$synced" = "yes" ]; then
            say "Pi clock is synced via NTP."
            return
        fi
        sleep 3
    done
    say "Pi clock not synced via NTP yet - setting it manually..."
    # -n: fails instead of asking for a password (see the one-time setup).
    if ssh -o ConnectTimeout=5 "$PI_USER@$PI_IP_FOUND" \
        "sudo -n date -u -s '$(date -u +%Y-%m-%dT%H:%M:%S)'" >/dev/null 2>&1; then
        say "Clock synced."
    else
        say "Passwordless sync failed - asking for the Pi's sudo password instead."
        ssh -t "$PI_USER@$PI_IP_FOUND" "sudo -v" &&
        ssh "$PI_USER@$PI_IP_FOUND" "sudo date -u -s '$(date -u +%Y-%m-%dT%H:%M:%S)'" >/dev/null \
            || die "Could not set the clock on the Pi."
    fi
}

start_bringup() {
    say "Starting bringup on the robot..."
    # bash -i loads the Pi's ~/.bashrc, so ROS and the TurtleBot workspace are sourced.
    open_term "Robot bringup" \
        "ssh -t $PI_USER@$PI_IP_FOUND \"bash -ic 'export TURTLEBOT3_MODEL=burger LDS_MODEL=$LDS_MODEL ROS_DOMAIN_ID=$DOMAIN_ID; ros2 launch turtlebot3_bringup robot.launch.py'\""

    say "Waiting for /scan and /odom from the robot..."
    for _ in $(seq 1 30); do
        topics=$(ros2 topic list 2>/dev/null)
        if grep -qx /scan <<<"$topics" && grep -qx /odom <<<"$topics"; then
            say "Robot is up."
            return
        fi
        sleep 2
    done
    die "No /scan or /odom after 60 s. Check the 'Robot bringup' window."
}

prepare_robot() {
    start_hotspot
    wait_for_pi
    sync_clock
    start_bringup
}

case "$1" in
    slam)
        prepare_robot
        slam_args="use_sim_time:=false"
        [ -f "$SLAM_PARAMS" ] && slam_args="$slam_args slam_params_file:=$SLAM_PARAMS"
        rviz_args=""
        [ -f "$RVIZ_CONFIG" ] && rviz_args="-d $RVIZ_CONFIG"

        say "Starting slam_toolbox, RViz and teleop..."
        open_term "SLAM"   "$ROS_ENV; ros2 launch slam_toolbox online_async_launch.py $slam_args"
        sleep 3
        open_term "RViz"   "$ROS_ENV; rviz2 $rviz_args"
        open_term "Teleop" "$ROS_ENV; ros2 run turtlebot3_teleop teleop_keyboard"
        say "Done. Drive in the 'Teleop' window. Save the map with: ./tb3.sh save"
        ;;
    save)
        say "Saving map to $MAP.yaml / $MAP.pgm..."
        ros2 run nav2_map_server map_saver_cli -f "$MAP" && say "Map saved."
        ;;
    nav)
        [ -f "$MAP.yaml" ] || die "No map at $MAP.yaml - run './tb3.sh slam' and './tb3.sh save' first."
        prepare_robot
        [ -f "$NAV_PARAMS" ] || die "No params file at $NAV_PARAMS"
        nav_args="map:=$MAP.yaml params_file:=$NAV_PARAMS use_sim_time:=false"
        say "Using params: $NAV_PARAMS"
        open_term "Navigation" "$ROS_ENV; ros2 launch turtlebot3_navigation2 navigation2.launch.py $nav_args"
        open_term "Teleop" "$ROS_ENV; ros2 run turtlebot3_teleop teleop_keyboard"
        say "Done. In RViz: set '2D Pose Estimate' first, then send a 'Nav2 Goal'."
        ;;
    stop)
        say "Stopping ROS on the laptop..."
        pkill -INT -f "slam_toolbox|navigation2.launch|teleop_keyboard|rviz2" 2>/dev/null
        PI_IP_FOUND=$(find_pi)
        if [ -n "$PI_IP_FOUND" ]; then
            say "Stopping bringup on the robot ($PI_IP_FOUND)..."
            ssh -o ConnectTimeout=5 "$PI_USER@$PI_IP_FOUND" "pkill -INT -f robot.launch.py" 2>/dev/null
        fi
        say "Stopped."
        ;;
    *)
        echo "Usage: $0 {slam|save|nav|stop}"
        exit 1
        ;;
esac
