# syntax=docker/dockerfile:1
FROM node:22-alpine AS build
WORKDIR /app

COPY frontend/package.json frontend/package-lock.json ./
RUN npm ci
COPY frontend/ ./

ARG NEXT_PUBLIC_SITE_URL=https://familiar-app.net
ARG NEXT_PUBLIC_TELEMETRY_URL=/v1/public
ENV NEXT_PUBLIC_SITE_URL=${NEXT_PUBLIC_SITE_URL}
ENV NEXT_PUBLIC_TELEMETRY_URL=${NEXT_PUBLIC_TELEMETRY_URL}

# Release links are read from GitHub during the static build. CI passes its
# token as a BuildKit secret, so it never ends up in an image layer.
RUN --mount=type=secret,id=github_token \
    if [ -f /run/secrets/github_token ]; then \
        GITHUB_TOKEN="$(cat /run/secrets/github_token)" npm run build; \
    else \
        npm run build; \
    fi

FROM caddy:2-alpine
COPY deploy/Caddyfile /etc/caddy/Caddyfile
COPY --from=build /app/out /srv
