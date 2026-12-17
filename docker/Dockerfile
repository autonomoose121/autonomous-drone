ARG ROS_DISTRO=jazzy

FROM ros:${ROS_DISTRO}

ARG ROS_DISTRO

# Stop apt from prompting for input during the build
ARG DEBIAN_FRONTEND=noninteractive

# UID/GID should match the host user to avoid permission issues on mounted volumes
ARG USERNAME=auto-drone
ARG USER_UID=1000
ARG USER_GID=$USER_UID

# Keep apt's downloaded .deb files so BuildKit cache mounts can reuse them across builds
RUN rm -f /etc/apt/apt.conf.d/docker-clean \
 && echo 'Binary::apt::APT::Keep-Downloaded-Packages "true";' > /etc/apt/apt.conf.d/keep-cache

# Remove the default ubuntu user and create custom user with passwordless sudo
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt/lists,sharing=locked \
    userdel -r ubuntu \
    && groupadd --gid $USER_GID $USERNAME \
    && useradd --uid $USER_UID --gid $USER_GID -m -s /bin/bash $USERNAME \
    && apt-get update \
    && apt-get install -y sudo \
    && echo "$USERNAME ALL=(root) NOPASSWD:ALL" > /etc/sudoers.d/$USERNAME \
    && chmod 0440 /etc/sudoers.d/$USERNAME \
    && usermod -aG dialout ${USERNAME}

###################################################
#  ADD DEPENDENCIES NEEDING ROOT PRIVILEGES BELOW #
###################################################

# SSH client so git can use the SSH agent forwarded from the host
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt/lists,sharing=locked \
    apt-get update && apt-get install -y \
    --no-install-recommends openssh-client

# Install MAVROS so that autonomous stack can communicate with FCU
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt/lists,sharing=locked \
    apt-get update && apt-get install -y \
    ros-${ROS_DISTRO}-mavros ros-${ROS_DISTRO}-mavros-extras \
    && /opt/ros/${ROS_DISTRO}/lib/mavros/install_geographiclib_datasets.sh

# mDNS (.local) name resolution, e.g. tcp://<hostname>.local:5762.
# Lookups go through the host's avahi-daemon via its mounted socket.
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt/lists,sharing=locked \
    apt-get update && apt-get install -y \
    --no-install-recommends libnss-mdns

# Foxglove WebSocket bridge so Lichtblick can visualize ROS topics
RUN --mount=type=cache,target=/var/cache/apt,sharing=locked \
    --mount=type=cache,target=/var/lib/apt/lists,sharing=locked \
    apt-get update && apt-get install -y \
    ros-${ROS_DISTRO}-foxglove-bridge

###################################################
#  ADD DEPENDENCIES NEEDING ROOT PRIVILEGES ABOVE #
###################################################

USER ${USERNAME}
ENV USER=${USERNAME}

###################################################
#  ADD DEPENDENCIES NEEDING USER PRIVILEGES BELOW #
###################################################


###################################################
#  ADD DEPENDENCIES NEEDING USER PRIVILEGES ABOVE #
###################################################

# Source the ROS environment in every new shell
RUN echo "source /opt/ros/${ROS_DISTRO}/setup.bash" >> /home/$USERNAME/.bashrc
