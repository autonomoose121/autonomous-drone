# Docker

The image is built by docker compose and you can do so in two ways:

1) By restarting the devcontainer:
    - Ctrl + Shift + P -> Rebuild and Reopen in container

2) By using the [start up script](../scripts/container_start_up.sh) for the container:
    - ./<path_to_script> <_arguments_for_docker_compose>
    Example: `./scripts/container_start_up.sh up -d --build`
    