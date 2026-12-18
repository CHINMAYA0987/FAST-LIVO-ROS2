#!/bin/bash
# Sets up the ROS environment, then runs the given command.
# Can also be sourced (e.g. from .bashrc) to set up an interactive shell.
#
#   DDS=fastdds|cyclonedds|zenoh   middleware to use (default: fastdds).
#                                  An explicit RMW_IMPLEMENTATION takes precedence.

if [ -z "${RMW_IMPLEMENTATION:-}" ]; then
  case "${DDS:-fastdds}" in
    fastdds | fastrtps) export RMW_IMPLEMENTATION=rmw_fastrtps_cpp ;;
    cyclonedds | cyclone) export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp ;;
    zenoh) export RMW_IMPLEMENTATION=rmw_zenoh_cpp ;;
    *)
      echo "entrypoint: unknown DDS='${DDS}' (use fastdds, cyclonedds or zenoh)" >&2
      [ "${BASH_SOURCE[0]}" != "$0" ] && return 1 || exit 1
      ;;
  esac
fi

_source() { if [ -f "$1" ]; then source "$1"; fi; }
set +u
_source "/opt/ros/${ROS_DISTRO}/setup.bash"
_source /opt/fast_livo_deps/local_setup.bash
_source /opt/fast_livo/local_setup.bash
_source /ws/install/local_setup.bash
unset -f _source

# Sourced: stop here. Executed: run the command.
if [ "${BASH_SOURCE[0]}" = "$0" ]; then
  exec "$@"
fi
