ARG ROS_DISTRO=jazzy

FROM ros:${ROS_DISTRO}

# Stop apt from prompting for input during the build
ARG DEBIAN_FRONTEND=noninteractive

# UID/GID should match the host user to avoid permission issues on mounted volumes
ARG USERNAME=auto-drone
ARG USER_UID=1000
ARG USER_GID=$USER_UID

# Remove the default ubuntu user and create custom user with passwordless sudo
RUN userdel -r ubuntu \
    && groupadd --gid $USER_GID $USERNAME \
    && useradd --uid $USER_UID --gid $USER_GID -m -s /bin/bash $USERNAME \
    && apt-get update \
    && apt-get install -y sudo \
    && echo "$USERNAME ALL=(root) NOPASSWD:ALL" > /etc/sudoers.d/$USERNAME \
    && chmod 0440 /etc/sudoers.d/$USERNAME \
    && usermod -aG dialout ${USERNAME} \
    && rm -rf /var/lib/apt/lists/*

###################################################
#  ADD DEPENDENCIES NEEDING ROOT PRIVILEGES BELOW #
###################################################

# SSH client so git can use the SSH agent forwarded from the host
RUN apt-get update && apt-get install -y \
    --no-install-recommends openssh-client \
    && rm -rf /var/lib/apt/lists/*

RUN apt-get update && apt-get install -y \
      ros-${ROS_DISTRO}-mavros ros-${ROS_DISTRO}-mavros-extras \
    && /opt/ros/${ROS_DISTRO}/lib/mavros/install_geographiclib_datasets.sh \
    && rm -rf /var/lib/apt/lists/*

# mDNS (.local) name resolution, e.g. tcp://<host_username>.local:5762.
# Lookups go through the host's avahi-daemon via its mounted socket.
RUN apt-get update && apt-get install -y \
    --no-install-recommends libnss-mdns \
    && rm -rf /var/lib/apt/lists/*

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
