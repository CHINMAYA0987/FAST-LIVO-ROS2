# FAST-LIVO2 for ROS 2 (Humble & Jazzy)

[![CI](../../actions/workflows/ci.yml/badge.svg)](../../actions/workflows/ci.yml)

FAST-LIVO2 is an efficient, accurate LiDAR-inertial-visual odometry and mapping system
([paper](https://arxiv.org/abs/2408.14035), [original code](https://github.com/hku-mars/FAST-LIVO2)).
This repository packages it as a clean ROS 2 package with Docker images for **Humble** and **Jazzy**,
a choice of middleware (**Fast DDS**, **Cyclone DDS**, **Zenoh**), and a dev container.

<p align="center"><img src="docs/images/framework.png" width="90%"></p>

## Quick start (Docker)

```bash
git clone --recurse-submodules <this-repo> fast_livo && cd fast_livo
docker compose build fast-livo                     # ROS_DISTRO=jazzy docker compose build ... for Jazzy
FAST_LIVO_CONFIG=avia docker compose up fast-livo  # loads ./config/avia/ at runtime
```

Feed it sensor data (live drivers or `ros2 bag play --clock`, with `USE_SIM_TIME=true`) and watch
`/cloud_registered` and `/aft_mapped_to_init` (e.g. `docker compose --profile viz up rviz`).
Results land in `./output/`.

Pick a middleware with `DDS=fastdds|cyclonedds|zenoh` — see [docs/docker.md](docs/docker.md#choosing-a-middleware).

## Documentation

| Page | What it covers |
| --- | --- |
| [Docker & Compose](docs/docker.md) | Image stages, compose services, middleware choice, reusing the services from another project |
| [Configuration](docs/configuration.md) | **Writing the YAML for your own sensor setup**, every parameter explained |
| [Running](docs/running.md) | Launch arguments, topics, TF frames, output files, datasets |
| [Native installation](docs/installation.md) | Building in your own colcon workspace without Docker |
| [Development](docs/development.md) | Dev container, building, tests, CI |

## Repository layout

```
├── CMakeLists.txt, package.xml   the fast_livo ROS 2 package
├── src/, include/                 C++ sources
├── launch/mapping.launch.py       the single launch file
├── config/<name>/                 one folder per sensor setup: params.yaml + camera.yaml
├── rviz/                          RViz configurations
├── test/                          unit tests (gtest) and a launch test
├── docker/                        Dockerfile (dev / test / deploy stages) and entrypoint
├── compose.yaml                   ready-to-use services
├── utils/                         git submodules: Sophus, vikit, livox_ros_driver2 (messages)
├── tools/                         offline helpers (NTU VIRAL evaluation, PCD → mesh)
└── docs/                          documentation
```

## Credits and license

- Original work: [FAST-LIVO2](https://github.com/hku-mars/FAST-LIVO2) by Chunran Zheng (HKU MARS Lab).
- ROS 2 port: [Robotic-Developer-Road/FAST-LIVO2](https://github.com/Robotic-Developer-Road/FAST-LIVO2/tree/humble)
  and [Rhymer-Lcy/FAST-LIVO2-ROS2-MID360-Fisheye](https://github.com/Rhymer-Lcy/FAST-LIVO2-ROS2-MID360-Fisheye).
- Related: [FAST-LIVO](https://arxiv.org/abs/2203.00893), [LIV_handhold](https://github.com/xuankuzcr/LIV_handhold)
  (hardware), [FAST-Calib](https://github.com/hku-mars/FAST-Calib) (LiDAR-camera calibration),
  [FAST-LIVO2 dataset](https://connecthkuhk-my.sharepoint.com/:f:/g/personal/zhengcr_connect_hku_hk/ErdFNQtjMxZOorYKDTtK4ugBkogXfq1OfDm90GECouuIQA?e=KngY9Z),
  [MARS-LVIG dataset](https://mars.hku.hk/dataset.html).

Released under [GPLv2](LICENSE). For commercial use contact Chunran Zheng <zhengcr@connect.hku.hk>
and Prof. Fu Zhang <fuzhang@hku.hk>.
