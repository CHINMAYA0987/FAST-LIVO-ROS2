# Native installation (without Docker)

[← README](../README.md) · [Docker](docker.md) · [Configuration](configuration.md) · [Running](running.md) · **Native install** · [Development](development.md)

Docker is the supported path ([docker.md](docker.md)). To build in your own workspace instead,
on Ubuntu 22.04 + Humble or Ubuntu 24.04 + Jazzy:

## 1. System dependencies

```bash
sudo apt install ros-$ROS_DISTRO-cv-bridge ros-$ROS_DISTRO-image-transport \
  ros-$ROS_DISTRO-pcl-conversions ros-$ROS_DISTRO-tf2-geometry-msgs ros-$ROS_DISTRO-tf2-ros \
  libpcl-dev libopencv-dev libeigen3-dev libfmt-dev libboost-dev
# optional middlewares
sudo apt install ros-$ROS_DISTRO-rmw-cyclonedds-cpp ros-$ROS_DISTRO-rmw-zenoh-cpp
```

## 2. Workspace

```bash
mkdir -p ~/fast_ws/src && cd ~/fast_ws/src
git clone --recurse-submodules <this-repo> fast_livo
```

The submodules in `utils/` provide the remaining dependencies:

| Submodule | Provides | How it is built |
| --- | --- | --- |
| `utils/Sophus` (1.22.10) | Lie groups | colcon picks it up as a plain CMake package |
| `utils/rpg_vikit_ros2_fisheye` | `vikit_common`, `vikit_ros` camera models | colcon packages |
| `utils/livox_ros_driver2` | `livox_ros_driver2/CustomMsg` | see below |

`fast_livo` only needs the Livox **message** definitions, not the driver or the Livox SDK.
If you already run `livox_ros_driver2`, source its workspace. Otherwise build a messages-only
package from the submodule — the same thing the Docker image does:

```bash
mkdir -p ~/fast_ws/src/livox_msgs && cd ~/fast_ws/src/livox_msgs
cp -r ../fast_livo/utils/livox_ros_driver2/msg .
# copy CMakeLists.txt and package.xml from the 'deps' stage of docker/Dockerfile
```

## 3. Build

```bash
cd ~/fast_ws
source /opt/ros/$ROS_DISTRO/setup.bash
colcon build --cmake-args -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_SOPHUS_TESTS=OFF -DBUILD_SOPHUS_EXAMPLES=OFF
source install/setup.bash
```

CMake options of `fast_livo`:

| Option | Default | Meaning |
| --- | --- | --- |
| `FAST_LIVO_NATIVE_OPT` | `ON` | `-march=native`. vikit is always built with it, so keep both consistent (mismatched Eigen alignment crashes at runtime). |
| `FAST_LIVO_INSTALL_CONFIG` | `ON` | install `config/` into the package share directory |

## 4. Run

```bash
ros2 launch fast_livo mapping.launch.py config:=avia
```

Without `FAST_LIVO_CONFIG_DIR` the launch file uses the configs installed with the package;
set `FAST_LIVO_CONFIG_DIR=~/fast_ws/src/fast_livo/config` to edit them without rebuilding.
More in [Running](running.md).
