ARG ROS_DISTRO=jazzy

FROM ros:${ROS_DISTRO}

ARG DEBIAN_FRONTEND=noninteractive

# User details
ARG USERNAME=auto-drone
ARG USER_UID=1000
ARG USER_GID=$USER_UID

# The shipped ubuntu user is removed and a new user with passwordless sudo rights is set up.
RUN userdel -r ubuntu \
    && groupadd --gid $USER_GID $USERNAME \
    && useradd --uid $USER_UID --gid $USER_GID -m -s /bin/bash $USERNAME \
    && apt-get update \
    && apt-get install -y sudo \
    && echo "$USERNAME ALL=(root) NOPASSWD:ALL" > /etc/sudoers.d/$USERNAME \
    && chmod 0440 /etc/sudoers.d/$USERNAME \
    && rm -rf /var/lib/apt/lists/*

###################################################
#  ADD DEPENDENCIES NEEDING ROOT PRIVILEGES BELOW #
###################################################



###################################################
#  ADD DEPENDENCIES NEEDING ROOT PRIVILEGES ABOVE #
###################################################

USER $USERNAME

###################################################
#  ADD DEPENDENCIES NEEDING USER PRIVILEGES BELOW #
###################################################


###################################################
#  ADD DEPENDENCIES NEEDING USER PRIVILEGES ABOVE #
###################################################
    
RUN echo "source /opt/ros/${ROS_DISTRO}/setup.bash" >> /home/$USERNAME/.bashrc
