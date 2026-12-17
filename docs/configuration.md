# Configuring FAST-LIVO2 for your sensors

[← README](../README.md) · [Docker](docker.md) · **Configuration** · [Running](running.md) · [Native install](installation.md) · [Development](development.md)

A *config* is a folder under `config/` with two ROS 2 parameter files:

```
config/<name>/
├── params.yaml   topics, extrinsics, LiDAR type, filter and estimator settings
└── camera.yaml   camera model and intrinsics
```

Select it at launch time with `config:=<name>` (or `FAST_LIVO_CONFIG=<name>` with compose).
Configs are read at runtime: the container mounts `./config` at `/config`, so editing a YAML only
needs a restart, never an image rebuild.

## Presets

| Folder | Sensors | Data |
| --- | --- | --- |
| `avia` | Livox Avia + pinhole camera | [FAST-LIVO2 dataset](https://connecthkuhk-my.sharepoint.com/:f:/g/personal/zhengcr_connect_hku_hk/ErdFNQtjMxZOorYKDTtK4ugBkogXfq1OfDm90GECouuIQA?e=KngY9Z) |
| `mars_lvig` | Livox Avia + pinhole camera (DJI M300) | [MARS-LVIG](https://mars.hku.hk/dataset.html) |
| `ntu_viral` | Ouster OS1-16 + uEye camera | [NTU VIRAL](https://ntu-aris.github.io/ntu_viral_dataset/) |
| `mid360_fisheye` | Livox Mid-360 + fisheye camera (JPEG) | self-collected |
| `template` | — | starting point for your own setup |

## Creating a config, step by step

### 1. Copy the template

```bash
cp -r config/template config/my_robot
```

Every value you must change is marked `TODO`. Start from a preset instead if your hardware matches one.

### 2. Topics

```yaml
common:
  lid_topic: "/lidar/points"
  imu_topic: "/imu/data"
  img_topic: "/camera/image_raw"
  enable_image_processing: false
```

- `lid_topic` type depends on `preprocess.lidar_type` (step 4).
- `imu_topic` is `sensor_msgs/Imu`. Accelerations may be in m/s² or in g; the scale is estimated during
  initialisation.
- `img_topic` is `sensor_msgs/Image`, or `sensor_msgs/CompressedImage` when
  `enable_image_processing: true` (JPEG is decoded inside the node, no republisher needed).

Check the types with `ros2 topic info <topic>`.

### 3. Pick what to fuse

| `img_en` | `lidar_en` | `imu.imu_en` | Mode |
| --- | --- | --- | --- |
| 1 | 1 | true | LiDAR-inertial-visual (LIVO) |
| 0 | 1 | true | LiDAR-inertial (LIO) |
| 0 | 1 | false | LiDAR-only |

Even with `img_en: 0` the node still reads `camera.yaml`, so keep a valid one.

### 4. LiDAR

```yaml
preprocess:
  lidar_type: 3
  scan_line: 16
  blind: 0.5
  point_filter_num: 3
  filter_size_surf: 0.1
```

| `lidar_type` | Sensor | Message on `lid_topic` | Expected point fields |
| --- | --- | --- | --- |
| 1 | Livox Avia / Horizon / HAP… | `livox_ros_driver2/CustomMsg` | — |
| 2 | Velodyne | `PointCloud2` | `x y z intensity time ring` |
| 3 | Ouster | `PointCloud2` | `x y z intensity t reflectivity ring ambient range` |
| 4 | Intel L515 | `PointCloud2` | `x y z rgb` |
| 5 | Hesai XT32 | `PointCloud2` | `x y z intensity timestamp ring` |
| 6 | Hesai Pandar128 | `PointCloud2` | `x y z timestamp` |
| 7 | Livox Mid-360 (driver `xfer_format: 0`) | `PointCloud2` | `x y z intensity tag line timestamp` |

- `scan_line`: number of rings/lines (6 for Avia, 4 for Mid-360, 16/32/64/128 for spinning LiDARs).
- `blind`: points closer than this many metres are dropped (removes the robot body).
- `point_filter_num`: keep every n-th point. Raise it for dense LiDARs to save CPU.
- `filter_size_surf`: voxel size used to downsample each scan. 0.1–0.5 m; smaller indoors.

### 5. Extrinsics

```yaml
extrin_calib:
  extrinsic_T: [x, y, z]          # LiDAR position in the IMU frame (m)
  extrinsic_R: [r00, r01, ..., r22]  # LiDAR → IMU rotation, row-major
  Rcl: [r00, r01, ..., r22]        # LiDAR → camera rotation, row-major
  Pcl: [x, y, z]                   # LiDAR origin in the camera frame (m)
```

- `extrinsic_*` maps a point from the LiDAR frame into the IMU frame: `p_imu = R · p_lidar + T`.
  For LiDARs with a built-in IMU (Livox, Ouster) take it from the datasheet; for Livox Avia it is
  `[0.04165, 0.02326, -0.0284]` with identity rotation.
- `Rcl`/`Pcl` maps a point from the LiDAR frame into the camera frame: `p_cam = Rcl · p_lidar + Pcl`.
  [FAST-Calib](https://github.com/hku-mars/FAST-Calib) prints values you can paste directly.
- A wrong sign or a transposed rotation is the most common cause of drift. Overlay
  `/cloud_registered` (coloured) on the camera image in RViz: colours should line up with edges.

### 6. Camera intrinsics (`camera.yaml`)

```yaml
camera:
  model: Pinhole
  width: 1280
  height: 1024
  scale: 0.5
  fx: 1293.5
  fy: 1293.3
  cx: 626.9
  cy: 522.8
  d0: -0.076   # k1
  d1: 0.123    # k2
  d2: -0.001   # p1
  d3: 0.0003   # p2
```

| `model` | Distortion keys | Use for |
| --- | --- | --- |
| `Pinhole` | `d0..d3` (radial-tangential k1, k2, p1, p2) | most cameras (ROS/OpenCV `plumb_bob`) |
| `EquidistantCamera` | `k1..k4` | fisheye lenses (OpenCV fisheye / Kalibr `equidistant`) |
| `PolynomialCamera` | `skew`, `k2..k7` | polynomial models |
| `ATAN` | `d0` | FOV/ATAN model (PTAM) |
| `Ocam` | `calib_file` | Scaramuzza OCamCalib |

`width`/`height` are the size of the images on the topic. `scale` resizes them before tracking
(0.5 halves the resolution, a good default above 1 MP). Intrinsics refer to the full-size image.

### 7. Timing

```yaml
time_offset:
  imu_time_offset: 0.0     # subtracted from IMU stamps
  img_time_offset: 0.0     # added to image stamps
  lidar_time_offset: 0.0   # added to LiDAR stamps
  exposure_time_init: 0.0
common:
  ros_driver_bug_fix: false
```

Hardware-synchronised sensors need all zeros. Otherwise estimate the offset (e.g. with Kalibr) and set
it here. `ros_driver_bug_fix: true` repairs whole-second jumps in LiDAR stamps from some Livox drivers.

### 8. Noise and estimator settings

The defaults in the template work for most setups. The ones worth touching:

| Key | Effect |
| --- | --- |
| `imu.acc_cov`, `imu.gyr_cov` | IMU noise. Raise for cheap or vibrating IMUs. |
| `imu.imu_int_frame` | IMU samples used for initialisation; keep the sensor still meanwhile. |
| `imu.gravity_est_en`, `imu.ba_bg_est_en` | Estimate gravity / IMU biases online. |
| `lio.voxel_size` | Map voxel size (m). ~0.5 outdoors, 0.25 indoors. |
| `lio.max_layer`, `lio.layer_init_num`, `lio.max_points_num` | Octree depth and points per voxel. |
| `lio.dept_err`, `lio.beam_err` | LiDAR range / bearing noise. |
| `lio.min_eigen_value` | Planarity threshold; lower accepts more planes. |
| `lio.min_iterations` | Number of LIO EKF iterations. |
| `vio.img_point_cov` | Photometric noise; raise if images are noisy or motion-blurred. |
| `vio.outlier_threshold` | Photometric error above which a patch is rejected. |
| `vio.patch_size`, `vio.patch_pyrimid_level` | Patch size and pyramid levels for alignment. |
| `vio.exposure_estimate_en` | Online exposure estimation (needed for auto-exposure cameras). |
| `vio.normal_en`, `vio.raycast_en`, `vio.inverse_composition_en` | Algorithm variants from the paper. |
| `local_map.map_sliding_en`, `half_map_size`, `sliding_thresh` | Bound the map around the robot for long runs. |
| `uav.imu_rate_odom` | Publish IMU-rate odometry on `/LIVO2/imu_propagate`. |
| `uav.gravity_align_en` | Rotate the world frame so that z is up. |

### 9. Outputs

| Key | Effect |
| --- | --- |
| `publish.dense_map_en` | Publish every point instead of the downsampled scan. |
| `publish.pub_effect_point_en`, `publish.pub_plane_en` | Debug clouds / voxel planes. |
| `publish.blind_rgb_points` | Skip colouring points closer than this. |
| `pcd_save.pcd_save_en`, `interval`, `filter_size_pcd` | Save the map as PCD (`-1` = one file at shutdown). |
| `pcd_save.colmap_output_en` | Export images and poses in COLMAP format (needs `interval: -1`). |
| `evo.seq_name` | Name used for files in `<output_dir>/result/`. |
| `evo.cov_log_path` | State/covariance CSV path (default `<output_dir>/result/<seq_name>_cov.csv`). |
| `common.output_dir` | Root of all written files; the launch argument `output_dir` sets it. |

## Testing a new config

```bash
FAST_LIVO_CONFIG=my_robot USE_SIM_TIME=true docker compose up fast-livo
ros2 bag play --clock <your_bag>
```

Keep the sensors still for the first ~1–2 s while the IMU initialises. If the node exits right away,
the log names the file or key it could not read. More in [Running](running.md#troubleshooting).
