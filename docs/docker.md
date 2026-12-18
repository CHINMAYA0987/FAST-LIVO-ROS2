# Docker & Compose

[← README](../README.md) · **Docker** · [Configuration](configuration.md) · [Running](running.md) · [Native install](installation.md) · [Development](development.md)

## Images

One [Dockerfile](../docker/Dockerfile) builds every image, for either distro:

| Stage | Base | Contents | Tag used by compose |
| --- | --- | --- | --- |
| `deploy` (default) | `ros:<distro>-ros-core` | the node and only the shared libraries it links | `fast_livo:<distro>` |
| `dev` | `ros:<distro>-ros-base` | compilers, all dependencies, RViz, gdb; non-root user `ros` | `fast_livo:<distro>-dev` |
| `test` | — | builds the package and runs `colcon test`; the build fails if a test fails | — |

```bash
docker build -f docker/Dockerfile --build-arg ROS_DISTRO=jazzy --target deploy -t fast_livo:jazzy .
```

Build arguments:

| Arg | Default | Meaning |
| --- | --- | --- |
| `ROS_DISTRO` | `humble` | `humble` or `jazzy` |
| `NATIVE_OPT` | `OFF` | `ON` compiles with `-march=native`: a bit faster, but the image then only runs on CPUs like the build machine. |

Dependencies come from the `utils/` submodules, bind-mounted into the build rather than copied, so
clone with `--recurse-submodules` (or run `git submodule update --init`). Configs are **not** part of
any image; they are mounted at runtime (below).

## Compose services

[`compose.yaml`](../compose.yaml) in the repo root:

| Service | Profile | Purpose |
| --- | --- | --- |
| `fast-livo` | — | runs `mapping.launch.py` with the selected config |
| `zenoh-router` | `zenoh` | Zenoh router, needed when `DDS=zenoh` |
| `rviz` | `viz` | RViz with `rviz/default.rviz` |
| `dev` | `dev` | interactive shell with the repo mounted at `/ws/src/fast_livo` |

Settings are environment variables; put them in a `.env` file next to `compose.yaml` or export them:

| Variable | Default | Meaning |
| --- | --- | --- |
| `ROS_DISTRO` | `humble` | image to build / run |
| `DDS` | `fastdds` | `fastdds`, `cyclonedds` or `zenoh` |
| `ROS_DOMAIN_ID` | `0` | ROS domain |
| `FAST_LIVO_CONFIG` | `avia` | config folder name |
| `FAST_LIVO_CONFIG_PATH` | `./config` | host directory mounted read-only at `/config` |
| `FAST_LIVO_OUTPUT_PATH` | `./output` | host directory for logs, PCD and COLMAP output |
| `USE_SIM_TIME` | `false` | `true` when playing bags with `--clock` |
| `NATIVE_OPT` | `OFF` | see build arguments |

Example `.env`:

```dotenv
ROS_DISTRO=jazzy
DDS=cyclonedds
FAST_LIVO_CONFIG=ntu_viral
USE_SIM_TIME=true
```

```bash
docker compose build fast-livo
docker compose up fast-livo
docker compose --profile viz up rviz      # needs: xhost +local:docker
```

All services use host networking and IPC so they talk to ROS 2 nodes on the host (and to each other
through shared memory).

## Choosing a middleware

Every image ships Fast DDS, Cyclone DDS and Zenoh. `DDS` selects one when the container starts
(`docker/entrypoint.sh` maps it to `RMW_IMPLEMENTATION`; setting `RMW_IMPLEMENTATION` directly also works).

| `DDS` | RMW | Notes |
| --- | --- | --- |
| `fastdds` | `rmw_fastrtps_cpp` | ROS 2 default. |
| `cyclonedds` | `rmw_cyclonedds_cpp` | Often better behaved on Wi-Fi and with large point clouds. Tune with `CYCLONEDDS_URI`. |
| `zenoh` | `rmw_zenoh_cpp` | Needs a router: `docker compose --profile zenoh up`. Tune with `ZENOH_ROUTER_CONFIG_URI` / `ZENOH_SESSION_CONFIG_URI`. |

All nodes that talk to each other — drivers, bag player, RViz — must use the same middleware.
Different middlewares do not discover each other.

```bash
DDS=zenoh docker compose --profile zenoh up        # router + fast-livo
```

To pass a middleware config file, mount it and point the variable at it, e.g. in a `compose.override.yaml`:

```yaml
services:
  fast-livo:
    environment:
      CYCLONEDDS_URI: file:///dds/cyclonedds.xml
    volumes:
      - ./cyclonedds.xml:/dds/cyclonedds.xml:ro
```

## Using the services from another project

Compose's `include` pulls these services into another project's compose file. Paths stay relative to
this repository, and every variable above still applies.

```yaml
# my_robot/compose.yaml
include:
  - path: third_party/fast_livo/compose.yaml

services:
  lidar-driver:
    image: my_lidar_driver
    network_mode: host
    environment:
      RMW_IMPLEMENTATION: rmw_cyclonedds_cpp

  fast-livo:                       # extend the included service
    environment:
      DDS: cyclonedds
    volumes:
      - ./fast_livo_config:/config:ro
```

Or set `FAST_LIVO_CONFIG_PATH=../../fast_livo_config` in `my_robot/.env` and leave the service untouched.

Without `include`, run the image directly:

```bash
docker run --rm --network host --ipc host \
  -e DDS=cyclonedds \
  -v $PWD/config:/config:ro -v $PWD/output:/output \
  fast_livo:humble \
  ros2 launch fast_livo mapping.launch.py config:=avia output_dir:=/output
```

## Image size and build time

- `deploy` is built on `ros-core` and contains only the runtime libraries the binaries link
  (`ldd` is resolved at build time). No compilers, headers or `-dev` packages.
- Binaries are stripped; `include/` directories are dropped.
- BuildKit cache mounts keep the apt cache and a ccache between builds, so a source change only
  recompiles what changed.
- `.dockerignore` sends only the files the build needs.
- In CI the layers are cached with the GitHub Actions cache.
