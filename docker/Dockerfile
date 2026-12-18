# syntax=docker/dockerfile:1.7
#
# Stages (pick one with --target):
#   dev     toolchain + all dependencies; mount the repo at /ws/src/fast_livo
#   test    builds the package and runs colcon test
#   deploy  minimal runtime image (default)
#
# Build:  docker build -f docker/Dockerfile --build-arg ROS_DISTRO=jazzy --target deploy .
# Configs are never baked in: mount them at /config at runtime.

ARG ROS_DISTRO=humble

# ---------------------------------------------------------------------------
FROM ros:${ROS_DISTRO}-ros-base AS build-base
ARG ROS_DISTRO
SHELL ["/bin/bash", "-o", "pipefail", "-c"]
ENV DEBIAN_FRONTEND=noninteractive \
    CCACHE_DIR=/ccache \
    CMAKE_C_COMPILER_LAUNCHER=ccache \
    CMAKE_CXX_COMPILER_LAUNCHER=ccache

RUN rm -f /etc/apt/apt.conf.d/docker-clean
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt,sharing=locked \
    apt-get update && apt-get install -y --no-install-recommends \
      ccache \
      libboost-dev \
      libeigen3-dev \
      libfmt-dev \
      libopencv-dev \
      libpcl-dev \
      ros-${ROS_DISTRO}-ament-cmake-gtest \
      ros-${ROS_DISTRO}-cv-bridge \
      ros-${ROS_DISTRO}-image-transport \
      ros-${ROS_DISTRO}-launch-testing-ament-cmake \
      ros-${ROS_DISTRO}-launch-testing-ros \
      ros-${ROS_DISTRO}-pcl-conversions \
      ros-${ROS_DISTRO}-rmw-cyclonedds-cpp \
      ros-${ROS_DISTRO}-rmw-zenoh-cpp \
      ros-${ROS_DISTRO}-rosidl-default-generators \
      ros-${ROS_DISTRO}-tf2-geometry-msgs \
      ros-${ROS_DISTRO}-tf2-ros

# ---------------------------------------------------------------------------
# Third-party dependencies, built from the utils/ submodules (bind-mounted, not copied).
FROM build-base AS deps
ARG ROS_DISTRO
ARG NATIVE_OPT=OFF
ENV DEPS_PREFIX=/opt/fast_livo_deps

RUN --mount=type=bind,source=utils/Sophus,target=/src/Sophus \
    cmake -S /src/Sophus -B /tmp/sophus -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_INSTALL_PREFIX=${DEPS_PREFIX} \
      -DBUILD_SOPHUS_TESTS=OFF -DBUILD_SOPHUS_EXAMPLES=OFF \
    && cmake --install /tmp/sophus && rm -rf /tmp/sophus

# Only the livox_ros_driver2 message definitions are needed (not the driver or its SDK).
# Same package name and .msg files, so it is wire-compatible with the real driver.
COPY <<'EOF' /tmp/livox_msgs/CMakeLists.txt
cmake_minimum_required(VERSION 3.8)
project(livox_ros_driver2)
find_package(ament_cmake REQUIRED)
find_package(rosidl_default_generators REQUIRED)
find_package(std_msgs REQUIRED)
rosidl_generate_interfaces(${PROJECT_NAME} msg/CustomPoint.msg msg/CustomMsg.msg DEPENDENCIES std_msgs)
ament_export_dependencies(rosidl_default_runtime)
ament_package()
EOF
COPY <<'EOF' /tmp/livox_msgs/package.xml
<?xml version="1.0"?>
<package format="3">
  <name>livox_ros_driver2</name>
  <version>1.0.0</version>
  <description>Message definitions of livox_ros_driver2 (messages only)</description>
  <maintainer email="dev@livoxtech.com">Livox</maintainer>
  <license>MIT</license>
  <buildtool_depend>ament_cmake</buildtool_depend>
  <build_depend>rosidl_default_generators</build_depend>
  <depend>std_msgs</depend>
  <exec_depend>rosidl_default_runtime</exec_depend>
  <member_of_group>rosidl_interface_packages</member_of_group>
  <export><build_type>ament_cmake</build_type></export>
</package>
EOF

# Patched in a scratch copy: vikit hardcodes -march=native (must match fast_livo's flags
# for Eigen alignment), and its unused img_align.cpp debug GUI and test binaries would
# pull OpenCV highgui (GTK, Mesa, ...) into the runtime image.
RUN --mount=type=bind,source=utils/rpg_vikit_ros2_fisheye,target=/src/vikit \
    --mount=type=bind,source=utils/livox_ros_driver2/msg,target=/src/livox_msg \
    --mount=type=cache,target=/ccache \
    set -e; mkdir -p /tmp/ws/src \
    && cp -r /src/vikit/vikit_common /src/vikit/vikit_ros /tmp/ws/src/ \
    && mv /tmp/livox_msgs /tmp/ws/src/ && cp -r /src/livox_msg /tmp/ws/src/livox_msgs/msg \
    && if [ "${NATIVE_OPT}" != "ON" ]; then sed -i 's/-march=native//' /tmp/ws/src/vikit_common/CMakeLists.txt; fi \
    && sed -i 's#src/img_align.cpp##; /opencv_highgui/d; s/ highgui / /' /tmp/ws/src/vikit_common/CMakeLists.txt \
    && sed -i '/^ADD_EXECUTABLE(test_/,/^)/d; /^TARGET_LINK_LIBRARIES(test_/d; /^TARGET_INCLUDE_DIRECTORIES(test_/,/^)/d; /^install(TARGETS test_/,/^)/d' \
         /tmp/ws/src/vikit_common/CMakeLists.txt \
    && . /opt/ros/${ROS_DISTRO}/setup.sh \
    && cd /tmp/ws && CMAKE_PREFIX_PATH=${DEPS_PREFIX}:${CMAKE_PREFIX_PATH} colcon build \
         --merge-install --install-base ${DEPS_PREFIX} \
         --event-handlers console_direct- \
         --cmake-args -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    && rm -rf /tmp/ws

COPY docker/entrypoint.sh /entrypoint.sh
ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]

# ---------------------------------------------------------------------------
FROM deps AS dev
ARG ROS_DISTRO
ARG USERNAME=ros
ARG USER_UID=1000
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt,sharing=locked \
    apt-get update && apt-get install -y --no-install-recommends \
      gdb \
      git \
      less \
      python3-pip \
      ros-${ROS_DISTRO}-rqt-graph \
      ros-${ROS_DISTRO}-rviz2 \
      sudo \
      vim
# Noble images ship an 'ubuntu' user with UID 1000; replace it with ours.
RUN if id ubuntu >/dev/null 2>&1; then userdel -r ubuntu; fi \
    && useradd -m -s /bin/bash -u ${USER_UID} ${USERNAME} \
    && echo "${USERNAME} ALL=(root) NOPASSWD:ALL" > /etc/sudoers.d/${USERNAME} \
    && mkdir -p /ws/src /ws/build /ws/install /ws/log /ccache && chown -R ${USERNAME}: /ws /ccache \
    && echo 'source /entrypoint.sh' >> /home/${USERNAME}/.bashrc
COPY <<'EOF' /etc/colcon-defaults.yaml
# utils/ packages are already installed in /opt/fast_livo_deps.
build:
  symlink-install: true
  packages-ignore: [sophus, vikit_common, vikit_ros]
  cmake-args: [-DCMAKE_BUILD_TYPE=RelWithDebInfo, -DCMAKE_EXPORT_COMPILE_COMMANDS=ON]
test:
  packages-ignore: [sophus, vikit_common, vikit_ros]
  ctest-args: [--output-on-failure]
EOF
ENV FAST_LIVO_CONFIG_DIR=/ws/src/fast_livo/config \
    COLCON_DEFAULTS_FILE=/etc/colcon-defaults.yaml
USER ${USERNAME}
WORKDIR /ws

# ---------------------------------------------------------------------------
FROM deps AS builder
ARG ROS_DISTRO
ARG NATIVE_OPT=OFF
WORKDIR /ws
COPY CMakeLists.txt package.xml src/fast_livo/
COPY include src/fast_livo/include
COPY src src/fast_livo/src
COPY launch src/fast_livo/launch
COPY rviz src/fast_livo/rviz
RUN --mount=type=cache,target=/ccache \
    . /entrypoint.sh && colcon build \
      --merge-install --install-base /opt/fast_livo \
      --event-handlers console_direct- \
      --cmake-args -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
        -DFAST_LIVO_NATIVE_OPT=${NATIVE_OPT} -DFAST_LIVO_INSTALL_CONFIG=OFF

# Stage a stripped, header-free copy of both installs plus every shared library they
# link. Copying libraries instead of installing their apt packages keeps out what
# those packages depend on but we never load (e.g. OpenCV -> GLX -> Mesa -> LLVM).
RUN set -e; . /entrypoint.sh; mkdir -p /runtime/libs \
    && cp -a /opt/fast_livo /runtime/fast_livo && cp -a /opt/fast_livo_deps /runtime/deps \
    && rm -rf /runtime/fast_livo/include /runtime/deps/include /runtime/deps/share/sophus \
    && find /runtime/fast_livo /runtime/deps -type f -name '*.so*' -exec strip --strip-unneeded {} + \
    && strip --strip-unneeded /runtime/fast_livo/lib/fast_livo/fastlivo_mapping \
    && find /runtime/fast_livo /runtime/deps -type f \( -name '*.so*' -o -perm -u+x \) \
         -exec sh -c 'head -c4 "$1" | grep -q ELF && ldd "$1"' _ {} \; > /tmp/ldd 2>/dev/null \
    && if grep 'not found' /tmp/ldd; then exit 1; fi \
    && awk '/=> \// {print $3}' /tmp/ldd | grep -v '^/opt/fast_livo' | sort -u \
       | while read -r lib; do \
           dir="/runtime/libs$(realpath "$(dirname "$lib")")"; \
           mkdir -p "$dir" && cp -L "$lib" "$dir/"; \
         done

# ---------------------------------------------------------------------------
FROM builder AS test
COPY config src/fast_livo/config
COPY test src/fast_livo/test
RUN --mount=type=cache,target=/ccache \
    . /entrypoint.sh && colcon build \
      --merge-install --install-base /opt/fast_livo \
      --event-handlers console_direct- \
      --cmake-args -DBUILD_TESTING=ON \
    && { colcon test --merge-install --install-base /opt/fast_livo \
           --event-handlers console_direct- --ctest-args --output-on-failure; \
         colcon test-result --verbose; }

# ---------------------------------------------------------------------------
FROM ros:${ROS_DISTRO}-ros-core AS deploy
ARG ROS_DISTRO
SHELL ["/bin/bash", "-o", "pipefail", "-c"]
ENV DEBIAN_FRONTEND=noninteractive \
    FAST_LIVO_CONFIG_DIR=/config
# Plugins loaded at runtime (middlewares, image transports, message typesupports)
# are invisible to ldd, so they come from apt.
RUN apt-get update && apt-get install -y --no-install-recommends \
      ros-${ROS_DISTRO}-image-transport \
      ros-${ROS_DISTRO}-rmw-cyclonedds-cpp \
      ros-${ROS_DISTRO}-rmw-zenoh-cpp \
      ros-${ROS_DISTRO}-tf2-ros \
    && rm -rf /var/lib/apt/lists/*
# Linked libraries: add only those the base image lacks.
RUN --mount=type=bind,from=builder,source=/runtime/libs,target=/runtime/libs \
    cp -anL /runtime/libs/. / && ldconfig
COPY --from=builder /runtime/deps /opt/fast_livo_deps
COPY --from=builder /runtime/fast_livo /opt/fast_livo
COPY docker/entrypoint.sh /entrypoint.sh
RUN . /entrypoint.sh \
    && ! ldd /opt/fast_livo/lib/fast_livo/fastlivo_mapping | grep 'not found'
VOLUME ["/config", "/output"]
ENTRYPOINT ["/entrypoint.sh"]
CMD ["ros2", "launch", "fast_livo", "mapping.launch.py", "output_dir:=/output"]
