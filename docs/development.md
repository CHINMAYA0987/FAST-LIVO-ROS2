# Development

[← README](../README.md) · [Docker](docker.md) · [Configuration](configuration.md) · [Running](running.md) · [Native install](installation.md) · **Development**

## Dev container (VS Code)

Open the repository in VS Code and run **Dev Containers: Reopen in Container**. Two configurations
are offered, one per distro (`.devcontainer/humble`, `.devcontainer/jazzy`). Both use the `dev` stage
of the Dockerfile:

- the repo is mounted at `/ws/src/fast_livo`; you work as user `ros` (UID matched to yours)
- `/ws/build`, `/ws/install` and the ccache live in Docker volumes, so rebuilds stay incremental
- host networking and IPC, so nodes on the host and in other containers are visible
- `DDS` and `ROS_DOMAIN_ID` are taken from your host environment

```bash
cd /ws
colcon build              # symlink-install, RelWithDebInfo, compile_commands.json
colcon test && colcon test-result --verbose
source install/setup.bash
ros2 launch fast_livo mapping.launch.py config:=avia use_rviz:=true
```

Configs are read straight from `/ws/src/fast_livo/config` (`FAST_LIVO_CONFIG_DIR`), so YAML edits only
need a node restart. For RViz from the container, allow X clients once on the host:
`xhost +local:docker`.

## Dev shell without VS Code

```bash
ROS_DISTRO=jazzy docker compose run --rm dev
```

Same image, mounts and volumes as above.

## Tests

| Test | What it checks |
| --- | --- |
| `test/test_math_utils.cpp` | SO(3) exp/log, Euler conversion, time stamp helpers |
| `test/test_pcd_writer.cpp` | the built-in PCD writer produces files PCL reads back identically |
| `test/test_node_startup.py` | the node starts from a preset config, advertises its outputs, writes to `output_dir`, and shuts down cleanly |

Run all of them for a distro exactly as CI does:

```bash
docker build -f docker/Dockerfile --build-arg ROS_DISTRO=jazzy --target test .
```

## Continuous integration

[`.github/workflows/ci.yml`](../.github/workflows/ci.yml) runs on every push and pull request to
`main`, for Humble and Jazzy:

1. builds the `test` stage (compiles the package and runs all tests; fails on any failure)
2. builds the `deploy` image
3. starts the deploy image with each middleware (`fastdds`, `cyclonedds`, `zenoh`)

Docker layers are cached in the GitHub Actions cache, so unchanged dependency stages are not rebuilt.

## Updating dependencies

The `utils/` submodules are pinned to specific commits:

```bash
git -C utils/Sophus fetch --tags && git -C utils/Sophus checkout <tag>
git add utils/Sophus && git commit -m "Bump Sophus"
```

Images rebuild the dependency stage automatically when a submodule changes.

## Code layout

| File | Role |
| --- | --- |
| `src/main.cpp` | node entry point |
| `src/LIVMapper.cpp` | ROS interface, measurement sync, LIO/VIO scheduling, publishing, logging |
| `src/IMU_Processing.cpp` | IMU initialisation, propagation, undistortion |
| `src/preprocess.cpp` | per-LiDAR point cloud conversion |
| `src/voxel_map.cpp` | voxel map and LIO update |
| `src/vio.cpp`, `frame.cpp`, `visual_point.cpp` | visual map and VIO update |
| `include/utils/` | small header helpers (SO(3) math, types, time, PCD writer) |
