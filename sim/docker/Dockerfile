FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive

ARG USERNAME=ap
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

RUN apt-get update && apt-get install -y \
    --no-install-recommends \
    git \
    ca-certificates \
    lsb-release \
    tzdata \
    && rm -rf /var/lib/apt/lists/*

USER ${USERNAME}
ENV USER=${USERNAME}

WORKDIR /home/${USERNAME}/

ARG AP_TAG="Copter-4.7.3"

RUN git clone --branch ${AP_TAG} --depth 1 --recurse-submodules --shallow-submodules \
    https://github.com/ArduPilot/ardupilot.git

WORKDIR /home/${USERNAME}/ardupilot
SHELL ["/bin/bash", "-c"]

RUN SKIP_AP_EXT_ENV=1 SKIP_AP_COV_ENV=1 SKIP_AP_GIT_CHECK=1 \
    DO_AP_STM_ENV=0 AP_DOCKER_BUILD=1 \
    Tools/environment_install/install-prereqs-ubuntu.sh -y \
    && . ~/.ardupilot_env \
    && ./waf configure --board=sitl \
    && ./waf copter \
    && sudo rm -rf /var/lib/apt/lists/*

RUN export ARDUPILOT_ENTRYPOINT="/home/${USERNAME}/ardupilot_entrypoint.sh" \
    && echo "#!/bin/bash" > $ARDUPILOT_ENTRYPOINT \
    && echo "set -e" >> $ARDUPILOT_ENTRYPOINT \
    && echo "source /home/${USERNAME}/.ardupilot_env" >> $ARDUPILOT_ENTRYPOINT \
    && echo 'exec "$@"' >> $ARDUPILOT_ENTRYPOINT \
    && chmod +x $ARDUPILOT_ENTRYPOINT \
    && sudo mv $ARDUPILOT_ENTRYPOINT /ardupilot_entrypoint.sh

RUN sudo apt-get update && sudo apt-get install -y --no-install-recommends flightgear \
    && sudo rm -rf /var/lib/apt/lists/*

# Debian/Ubuntu install fgfs to /usr/games, which isn't on the default PATH
ENV PATH="${PATH}:/usr/games"

COPY scripts/sim_launch.sh /usr/local/bin/sim_launch.sh

ENTRYPOINT ["/ardupilot_entrypoint.sh"]
CMD ["sim_launch.sh"]
