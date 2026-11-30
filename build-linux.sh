#!/usr/bin/env bash

# This script is used to build all of the Linux versions of the game using the Docker container
# All builds are output to the dist folder

set -e

mkdir -p build

rm -drf dist/* || true

if ! docker buildx inspect kenbuilder >/dev/null 2>&1; then
    docker buildx create --driver=docker-container --name=kenbuilder
fi
docker buildx use kenbuilder

common_args=(-t kenbuilder --platform=linux/amd64,linux/i386,linux/arm64,linux/arm/v7,linux/ppc64le)

# If running from GHA, cache the base builder layers to the the Github Actions cache.
if [[ "${GITHUB_ACTIONS:-}" == "true" ]]; then
    scope=kenbuilder-dependencies

    # Import from GHA cache
    common_args+=(--cache-from=type=gha,scope=$scope)

    if [[ "${GITHUB_EVENT_NAME:-}" != "pull_request" ]]; then
        # If this build was not triggered by a pull request, then rebuild the base
        # layers (if not already cached), then export them to the cache
        docker buildx build "${common_args[@]}" --target=builder --cache-to=type=gha,mode=max,scope=$scope .
    fi
fi

docker buildx build "${common_args[@]}" --output=dist --target=ken .
