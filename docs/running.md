# Running

[← README](../README.md) · [Docker](docker.md) · [Configuration](configuration.md) · **Running** · [Native install](installation.md) · [Development](development.md)

## Launch file

Everything starts from one launch file:

```bash
ros2 launch fast_livo mapping.launch.py config:=ntu_viral use_sim_time:=true use_rviz:=true
```

| Argument | Default | Meaning |
| --- | --- | --- |
| `config` | `avia` | config folder name (see [Configuration](configuration.md)) |
| `config_dir` | `$FAST_LIVO_CONFIG_DIR`, else the installed presets | where config folders live (`/config` in containers) |
| `params_file`, `camera_file` | — | use these files instead of a config folder |
| `output_dir` | `$ROS_HOME/fast_livo` (`~/.ros/fast_livo`) | where logs, PCD and COLMAP output are written (`/output` with compose) |
| `use_sim_time` | `false` | `true` when replaying bags with `--clock` |
| `use_rviz` | `false` | also start RViz |
| `rviz_config` | `rviz/default.rviz` | RViz layout (`ntu_viral.rviz`, `mars_lvig.rviz` also installed) |

With compose the same arguments are set through `FAST_LIVO_CONFIG`, `USE_SIM_TIME`, … (see [Docker](docker.md#compose-services)).

## Inputs

```mermaid
flowchart LR
  L[LiDAR] -- lid_topic --> M((laserMapping))
  I[IMU] -- imu_topic --> M
  C[Camera] -- img_topic --> M
  M -- odometry, path, clouds --> R[topics]
  M -- camera_init → aft_mapped --> T[TF]
  M -- logs, PCD, COLMAP --> F[(output_dir)]
```

Topic names and types come from the config (`common.lid_topic`, `imu_topic`, `img_topic`).
The node only needs these three streams; LiDAR drivers, camera drivers and bag players run in
their own processes or containers.

**Replaying a bag:** start the mapper with `use_sim_time:=true`, then

```bash
ros2 bag play <bag> --clock
```

Use the same `DDS` / `RMW_IMPLEMENTATION` and `ROS_DOMAIN_ID` for the player as for the container.

Livox bags need the `livox_ros_driver2/msg/CustomMsg` type. It is built into the images, so you can
play such bags from inside the dev container (`docker compose run --rm dev`), or install
`livox_ros_driver2` on the host.

## Outputs

### Topics

| Topic | Type | Content |
| --- | --- | --- |
| `/aft_mapped_to_init` | `nav_msgs/Odometry` | pose of the IMU in `camera_init` |
| `/path` | `nav_msgs/Path` | trajectory |
| `/cloud_registered` | `sensor_msgs/PointCloud2` | current scan in the world frame (RGB-coloured in LIVO mode) |
| `/cloud_effected` | `sensor_msgs/PointCloud2` | points used in the update (`publish.pub_effect_point_en`) |
| `/rgb_img` | `sensor_msgs/Image` | camera image with tracked patches |
| `/planes` | `visualization_msgs/MarkerArray` | voxel-map planes (`publish.pub_plane_en`) |
| `/livo/pose_cov` | `geometry_msgs/PoseWithCovarianceStamped` | pose + 6×6 covariance after each LIO/VIO update; `frame_id` is `camera_init\|lio` or `camera_init\|vio` |
| `/LIVO2/imu_propagate` | `nav_msgs/Odometry` | IMU-rate odometry (`uav.imu_rate_odom`) |
| `/mavros/vision_pose/pose` | `geometry_msgs/PoseStamped` | pose for PX4/ArduPilot via MAVROS |

### TF

`camera_init` → `aft_mapped` (the IMU body). `camera_init` is the IMU pose at start-up; with
`uav.gravity_align_en: true` its z axis points up. Publish a static transform from your robot's
frames to connect them.

### Files

Written below `output_dir`:

| Path | When |
| --- | --- |
| `result/<seq_name>_cov.csv` | always: state, covariance and per-update diagnostics (path overridable with `evo.cov_log_path`) |
| `PCD/all_raw_points.pcd`, `PCD/all_downsampled_points.pcd` | `pcd_save.pcd_save_en: true`, `interval: -1`, written on shutdown |
| `PCD/<n>.pcd` | `pcd_save.pcd_save_en: true`, `interval: n` |
| `Colmap/` | `pcd_save.colmap_output_en: true` |

Stop the node with Ctrl-C (or `docker compose stop`) so the final PCD is written.
Files created by the container belong to root; `sudo chown -R $USER output/` if needed.

## Offline tools

[`tools/`](../tools) holds helpers that are not part of the ROS package:

- `tools/evaluation/ntu_viral/` — convert NTU VIRAL ground truth and evaluate trajectories with `evo`
  (see its README).
- `tools/pcd_to_mesh.py` — build a mesh from saved PCD scans with Open3D.

## Troubleshooting

| Symptom | Likely cause |
| --- | --- |
| `fast_livo config file not found` | wrong `config`, or the config directory is not mounted at `/config` |
| `Camera model not correctly specified` | missing or misspelt `camera.model` in `camera.yaml` |
| Node runs but never prints `FIRST LIDAR FRAME` | wrong topic names or types, different middleware / domain, or `use_sim_time` without `--clock` |
| `lidar loop back` / `imu loop back` | bag looped or timestamps jump; restart the node with the bag |
| Map drifts or tears | extrinsics (see [Configuration › Extrinsics](configuration.md#5-extrinsics)), time offsets, or `lidar_type` mismatch |
| Nothing received with `DDS=zenoh` | no router running: `docker compose --profile zenoh up` |
| `Illegal instruction` | image built with `NATIVE_OPT=ON` on a different CPU |
